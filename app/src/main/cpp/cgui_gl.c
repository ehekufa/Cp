#include <jni.h>
#include <GLES3/gl3.h>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include "cgui_gl.h"

#define ATLAS_COLUMNS 32
#define ATLAS_CELL_W 32
#define ATLAS_CELL_H 40
#define ATLAS_WIDTH (ATLAS_COLUMNS * ATLAS_CELL_W)
#define ATLAS_HEIGHT 960
#define MAX_FONT_ASSET_BYTES (16 * 1024 * 1024)
#define TEXT_VERTEX_FLOATS (6 * 5)

static GLuint program;
static GLuint font_texture;
static uint8_t *font_alpha;
static GLfloat *text_vertices;
static size_t text_vertices_capacity;
static size_t text_vertices_used;
static GLint position_attribute;
static GLint uv_attribute;
static GLint coverage_attribute;
static GLint color_uniform;
static GLint texture_uniform;
static GLint text_mode_uniform;
static int screen_width;
static int screen_height;
static char *menu_titles;
static char *program_output;
static unsigned visible_item_count;
static int ui_controls_mode;
static pthread_mutex_t state_mutex = PTHREAD_MUTEX_INITIALIZER;

static const char *vertex_shader_source =
    "#version 300 es\n"
    "in vec2 aPosition; in vec2 aUV; in float aCoverage;"
    "out vec2 vUV; out float vCoverage;"
    "void main(){ gl_Position=vec4(aPosition,0.0,1.0); vUV=aUV; vCoverage=aCoverage; }";
static const char *fragment_shader_source =
    "#version 300 es\nprecision mediump float; uniform vec4 uColor; uniform sampler2D uFont;"
    "uniform float uTextMode; in vec2 vUV; in float vCoverage; out vec4 fragColor;"
    "void main(){ float a=mix(1.0,texture(uFont,vUV).a,uTextMode); fragColor=vec4(uColor.rgb,uColor.a*vCoverage*a); }";

static char *copy_text(const char *value) {
    if (value == NULL) return NULL;
    const size_t size = strlen(value) + 1;
    char *copy = (char *)malloc(size);
    if (copy != NULL) memcpy(copy, value, size);
    return copy;
}

static char *copy_jstring(JNIEnv *env, jstring value) {
    if (value == NULL) return NULL;
    const char *utf = (*env)->GetStringUTFChars(env, value, NULL);
    if (utf == NULL) return NULL;
    char *copy = copy_text(utf);
    (*env)->ReleaseStringUTFChars(env, value, utf);
    return copy;
}

static unsigned codepoint_for_glyph(unsigned index) {
    if (index < 95) return 32 + index;
    if (index < 191) return 0x00a0 + index - 95;
    if (index < 447) return 0x0400 + index - 191;
    return 0x2500 + index - 447;
}

static int load_font_asset(AAssetManager *assets, const char *path) {
    if (assets == NULL || path == NULL || *path == '\0') return -1;
    AAsset *asset = AAssetManager_open(assets, path, AASSET_MODE_BUFFER);
    if (asset == NULL) return -1;
    const off_t length = AAsset_getLength(asset);
    if (length <= 0 || length > MAX_FONT_ASSET_BYTES) { AAsset_close(asset); return -1; }
    unsigned char *data = (unsigned char *)malloc((size_t)length);
    if (data == NULL) { AAsset_close(asset); return -1; }
    const off_t read_bytes = (off_t)AAsset_read(asset, data, (size_t)length);
    AAsset_close(asset);
    if (read_bytes != length) { free(data); return -1; }

    stbtt_fontinfo font;
    const int offset = stbtt_GetFontOffsetForIndex(data, 0);
    if (offset < 0 || !stbtt_InitFont(&font, data, offset)) { free(data); return -1; }
    const float scale = stbtt_ScaleForPixelHeight(&font, 28.0f);
    uint8_t *atlas = (uint8_t *)calloc((size_t)ATLAS_WIDTH * ATLAS_HEIGHT, 1);
    if (atlas == NULL) { free(data); return -1; }
    for (unsigned index = 0; index < 703; ++index) {
        const unsigned cp = codepoint_for_glyph(index);
        int glyph_width = 0, glyph_height = 0, x_offset = 0, y_offset = 0;
        unsigned char *glyph = stbtt_GetCodepointBitmap(&font, scale, scale, (int)cp,
                                                         &glyph_width, &glyph_height, &x_offset, &y_offset);
        if (glyph == NULL || glyph_width <= 0 || glyph_height <= 0) { stbtt_FreeBitmap(glyph, NULL); continue; }
        const int cell_x = (int)(index % ATLAS_COLUMNS) * ATLAS_CELL_W;
        const int cell_y = (int)(index / ATLAS_COLUMNS) * ATLAS_CELL_H;
        (void)x_offset;
        const int dest_x = cell_x + (ATLAS_CELL_W - glyph_width) / 2;
        const int baseline = cell_y + 31;
        const int dest_y = baseline + y_offset;
        for (int gy = 0; gy < glyph_height; ++gy) {
            const int dy = dest_y + gy;
            if (dy < cell_y || dy >= cell_y + ATLAS_CELL_H) continue;
            for (int gx = 0; gx < glyph_width; ++gx) {
                const int dx = dest_x + gx;
                if (dx >= cell_x && dx < cell_x + ATLAS_CELL_W)
                    atlas[(size_t)dy * ATLAS_WIDTH + (size_t)dx] = glyph[(size_t)gy * glyph_width + (size_t)gx];
            }
        }
        stbtt_FreeBitmap(glyph, NULL);
    }
    free(data);
    free(font_alpha);
    font_alpha = atlas;
    return 0;
}

static GLuint compile_shader(GLenum kind, const char *source) {
    GLuint shader = glCreateShader(kind);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    GLint okay = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &okay);
    if (!okay) { glDeleteShader(shader); return 0; }
    return shader;
}

int cgui_gl_surface_created(AAssetManager *assets, const char *font_asset_path) {
    if (load_font_asset(assets, font_asset_path) != 0) return -1;
    GLuint vertex = compile_shader(GL_VERTEX_SHADER, vertex_shader_source);
    GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, fragment_shader_source);
    if (vertex == 0 || fragment == 0) return -1;
    program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) { glDeleteProgram(program); program = 0; return -1; }
    position_attribute = glGetAttribLocation(program, "aPosition");
    uv_attribute = glGetAttribLocation(program, "aUV");
    coverage_attribute = glGetAttribLocation(program, "aCoverage");
    color_uniform = glGetUniformLocation(program, "uColor");
    texture_uniform = glGetUniformLocation(program, "uFont");
    text_mode_uniform = glGetUniformLocation(program, "uTextMode");
    glGenTextures(1, &font_texture);
    glBindTexture(GL_TEXTURE_2D, font_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, ATLAS_WIDTH, ATLAS_HEIGHT, 0, GL_ALPHA, GL_UNSIGNED_BYTE, font_alpha);
    glUniform1i(texture_uniform, 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return 0;
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSurfaceCreated(JNIEnv *env, jclass type, jobject java_assets, jstring font_path) {
    (void)type;
    AAssetManager *assets = AAssetManager_fromJava(env, java_assets);
    char *path = copy_jstring(env, font_path);
    int result = cgui_gl_surface_created(assets, path);
    if (result != 0 && (path == NULL || strcmp(path, "fonts/DejaVuSans.ttf") != 0)) {
        __android_log_print(ANDROID_LOG_WARN, "CpH26NY", "Unable to load configured font %s; falling back to DejaVu Sans", path != NULL ? path : "(null)");
        result = cgui_gl_surface_created(assets, "fonts/DejaVuSans.ttf");
    }
    if (result != 0) __android_log_print(ANDROID_LOG_ERROR, "CpH26NY", "Failed to load bundled OpenGL fallback font");
    free(path);
}

void cgui_gl_set_state(const char *titles, const char *output, int controls_mode) {
    char *new_titles = copy_text(titles);
    char *new_output = copy_text(output);
    pthread_mutex_lock(&state_mutex);
    free(menu_titles);
    free(program_output);
    menu_titles = new_titles;
    program_output = new_output;
    ui_controls_mode = controls_mode != 0;
    pthread_mutex_unlock(&state_mutex);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetState(JNIEnv *env, jclass type, jstring titles, jstring output, jint controls_mode) {
    (void)type;
    char *title_text = copy_jstring(env, titles);
    char *output_text = copy_jstring(env, output);
    cgui_gl_set_state(title_text, output_text, controls_mode);
    free(title_text);
    free(output_text);
}

static void submit_quad(float x, float y, float width, float height, uint32_t color, float coverage) {
    const GLfloat x0 = 2.0f * x / (float)screen_width - 1.0f;
    const GLfloat x1 = 2.0f * (x + width) / (float)screen_width - 1.0f;
    const GLfloat y0 = 1.0f - 2.0f * y / (float)screen_height;
    const GLfloat y1 = 1.0f - 2.0f * (y + height) / (float)screen_height;
    const GLfloat vertices[] = {
        x0,y0,0,0,coverage, x0,y1,0,1,coverage, x1,y1,1,1,coverage,
        x0,y0,0,0,coverage, x1,y1,1,1,coverage, x1,y0,1,0,coverage
    };
    const GLfloat rgba[] = {
        ((color >> 16) & 255) / 255.0f,
        ((color >> 8) & 255) / 255.0f,
        (color & 255) / 255.0f,
        ((color >> 24) & 255) / 255.0f
    };
    glUniform4fv(color_uniform, 1, rgba);
    glUniform1f(text_mode_uniform, 0.0f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, font_texture);
    const GLsizei stride = 5 * (GLsizei)sizeof(GLfloat);
    glVertexAttribPointer((GLuint)position_attribute, 2, GL_FLOAT, GL_FALSE, stride, vertices);
    glVertexAttribPointer((GLuint)uv_attribute, 2, GL_FLOAT, GL_FALSE, stride, vertices + 2);
    glVertexAttribPointer((GLuint)coverage_attribute, 1, GL_FLOAT, GL_FALSE, stride, vertices + 4);
    glEnableVertexAttribArray((GLuint)position_attribute);
    glEnableVertexAttribArray((GLuint)uv_attribute);
    glEnableVertexAttribArray((GLuint)coverage_attribute);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

static void rectangle(float x, float y, float width, float height, uint32_t color) {
    submit_quad(x, y, width, height, color, 1.0f);
}

static unsigned utf8_next(const unsigned char **text) {
    const unsigned char *s = *text;
    unsigned value;
    if (*s < 0x80) { value = *s; *text = s + 1; return value; }
    if ((*s & 0xe0) == 0xc0 && s[1] != 0) { value = ((unsigned)(s[0] & 0x1f) << 6) | (s[1] & 0x3f); *text = s + 2; return value; }
    if ((*s & 0xf0) == 0xe0 && s[1] != 0 && s[2] != 0) {
        value = ((unsigned)(s[0] & 0x0f) << 12) | ((unsigned)(s[1] & 0x3f) << 6) | (s[2] & 0x3f); *text = s + 3; return value;
    }
    if ((*s & 0xf8) == 0xf0 && s[1] != 0 && s[2] != 0 && s[3] != 0) {
        value = ((unsigned)(s[0] & 7) << 18) | ((unsigned)(s[1] & 0x3f) << 12) | ((unsigned)(s[2] & 0x3f) << 6) | (s[3] & 0x3f); *text = s + 4; return value;
    }
    *text = s + 1;
    return '?';
}

static unsigned glyph_index(unsigned cp) {
    if (cp >= 32 && cp <= 126) return cp - 32;
    if (cp >= 0xa0 && cp <= 0xff) return 95 + cp - 0xa0;
    if (cp >= 0x400 && cp <= 0x4ff) return 191 + cp - 0x400;
    if (cp >= 0x2500 && cp <= 0x25ff) return 447 + cp - 0x2500;
    return (unsigned)'?' - 32;
}

static int append_text_glyph(float x, float y, float width, float height, unsigned index) {
    if (text_vertices_used + TEXT_VERTEX_FLOATS > text_vertices_capacity) {
        size_t capacity = text_vertices_capacity == 0 ? TEXT_VERTEX_FLOATS : text_vertices_capacity;
        while (capacity < text_vertices_used + TEXT_VERTEX_FLOATS) capacity *= 2;
        GLfloat *grown = (GLfloat *)realloc(text_vertices, capacity * sizeof(GLfloat));
        if (grown == NULL) return 0;
        text_vertices = grown;
        text_vertices_capacity = capacity;
    }
    const GLfloat x0 = 2.0f * x / (float)screen_width - 1.0f;
    const GLfloat x1 = 2.0f * (x + width) / (float)screen_width - 1.0f;
    const GLfloat y0 = 1.0f - 2.0f * y / (float)screen_height;
    const GLfloat y1 = 1.0f - 2.0f * (y + height) / (float)screen_height;
    const float cell_x = (float)((index % ATLAS_COLUMNS) * ATLAS_CELL_W);
    const float cell_y = (float)((index / ATLAS_COLUMNS) * ATLAS_CELL_H);
    const float u0 = (cell_x + 0.5f) / ATLAS_WIDTH;
    const float u1 = (cell_x + ATLAS_CELL_W - 0.5f) / ATLAS_WIDTH;
    const float v0 = (cell_y + 0.5f) / ATLAS_HEIGHT;
    const float v1 = (cell_y + ATLAS_CELL_H - 0.5f) / ATLAS_HEIGHT;
    const GLfloat quad[] = {
        x0,y0,u0,v0,1, x0,y1,u0,v1,1, x1,y1,u1,v1,1,
        x0,y0,u0,v0,1, x1,y1,u1,v1,1, x1,y0,u1,v0,1
    };
    _Static_assert(sizeof(quad) == TEXT_VERTEX_FLOATS * sizeof(GLfloat), "glyph vertex stride mismatch");
    memcpy(text_vertices + text_vertices_used, quad, sizeof(quad));
    text_vertices_used += TEXT_VERTEX_FLOATS;
    return 1;
}

static void text_line(const char *text, float x, float y, float size, float max_width, uint32_t color) {
    if (text == NULL || font_alpha == NULL || screen_width <= 0 || screen_height <= 0) return;
    const unsigned char *cursor = (const unsigned char *)text;
    const float advance = size * 0.66f;
    const float glyph_width = size * 0.86f;
    const float glyph_height = size * 1.12f;
    float origin_x = x;
    text_vertices_used = 0;
    while (*cursor != 0) {
        const unsigned cp = utf8_next(&cursor);
        if (cp == '\n') { x = origin_x; y += size * 1.35f; continue; }
        if (x + advance > origin_x + max_width) { x = origin_x; y += size * 1.35f; }
        if (!append_text_glyph(x, y, glyph_width, glyph_height, glyph_index(cp))) break;
        x += advance;
    }
    if (text_vertices_used == 0) return;
    const GLfloat rgba[] = {
        ((color >> 16) & 255) / 255.0f, ((color >> 8) & 255) / 255.0f,
        (color & 255) / 255.0f, ((color >> 24) & 255) / 255.0f
    };
    glUniform4fv(color_uniform, 1, rgba);
    glUniform1f(text_mode_uniform, 1.0f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, font_texture);
    const GLsizei stride = 5 * (GLsizei)sizeof(GLfloat);
    glVertexAttribPointer((GLuint)position_attribute, 2, GL_FLOAT, GL_FALSE, stride, text_vertices);
    glVertexAttribPointer((GLuint)uv_attribute, 2, GL_FLOAT, GL_FALSE, stride, text_vertices + 2);
    glVertexAttribPointer((GLuint)coverage_attribute, 1, GL_FLOAT, GL_FALSE, stride, text_vertices + 4);
    glEnableVertexAttribArray((GLuint)position_attribute);
    glEnableVertexAttribArray((GLuint)uv_attribute);
    glEnableVertexAttribArray((GLuint)coverage_attribute);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(text_vertices_used / 5));
}

static unsigned count_lines(const char *text) {
    if (text == NULL || *text == 0) return 0;
    unsigned lines = 1;
    for (const char *p = text; *p; ++p) if (*p == '\n') ++lines;
    return lines;
}

static void render_landscape(const char *titles, const char *output, float scale, float pad) {
    const float left_width = (float)screen_width * 0.47f;
    const float right_x = (float)screen_width * 0.52f;
    const float right_width = (float)screen_width - right_x - pad;
    rectangle(pad, 16*scale, 48*scale, 48*scale, 0xff8cf2bd);
    text_line("C+", pad + 9*scale, 28*scale, 20*scale, 34*scale, 0xff0c111b);
    text_line("CpH26NY", 78*scale, 18*scale, 17*scale, 180*scale, 0xffeff4fb);
    text_line("OPENGL ES 3.0  /  C+ PROJECT", 78*scale, 43*scale, 10*scale, 240*scale, 0xff8cf2bd);
    text_line("2026", (float)screen_width - 70*scale, 28*scale, 12*scale, 52*scale, 0xffffd477);
    text_line(ui_controls_mode ? "Игра" : "Что запустить?", pad, 84*scale, 23*scale, left_width - 2*pad, 0xffeff4fb);
    text_line(ui_controls_mode ? "Действия игры" : "Программы из main.cp", pad, 116*scale, 12*scale, left_width - 2*pad, 0xff8d9bb0);

    unsigned available = (unsigned)((((float)screen_height / scale) - 190.0f) / 53.0f);
    if (available < 1) available = 1;
    if (available > 12) available = 12;
    unsigned count = count_lines(titles);
    if (count > available) count = available;
    visible_item_count = count;
    const float row_y = 145*scale;
    const float row_step = 53*scale;
    char *copy = copy_text(titles);
    if (copy != NULL) {
        unsigned index = 0;
        for (char *line = strtok(copy, "\n"); line != NULL && index < count; line = strtok(NULL, "\n"), ++index) {
            const float y = row_y + index * row_step;
            rectangle(pad, y, left_width - 2*pad, 45*scale, 0xff141d2b);
            text_line(line, pad + 12*scale, y + 13*scale, 15*scale, left_width - 4*pad - 36*scale, 0xffeff4fb);
            text_line(">", left_width - 33*scale, y + 12*scale, 18*scale, 22*scale, 0xff8cf2bd);
        }
        free(copy);
    }

    text_line("ВЫВОД C+", right_x, 84*scale, 12*scale, right_width, 0xffa6b4c7);
    const float output_y = 108*scale;
    const float output_height = (float)screen_height - output_y - 22*scale;
    rectangle(right_x, output_y, right_width, output_height, 0xff141d2b);
    if (output != NULL && *output != 0) text_line(output, right_x + 13*scale, output_y + 16*scale, 14*scale, right_width - 26*scale, 0xff8cf2bd);
    else text_line("Выбери программу слева.", right_x + 13*scale, output_y + 16*scale, 14*scale, right_width - 26*scale, 0xff8d9bb0);
    text_line("MAIN.CP  >  GAME(...)  >  TEST/*.CP", pad, (float)screen_height - 14*scale, 9*scale, left_width - 2*pad, 0xff8d9bb0);
}

void cgui_gl_render(int width, int height) {
    if (width <= 0 || height <= 0 || program == 0) return;
    screen_width = width;
    screen_height = height;
    glViewport(0, 0, width, height);
    glClearColor(12.0f/255.0f, 17.0f/255.0f, 27.0f/255.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(program);

    pthread_mutex_lock(&state_mutex);
    const char *titles = menu_titles != NULL ? menu_titles : "";
    const char *output = program_output != NULL ? program_output : "";
    if (width > height * 1.1f) {
        const float horizontal_scale = (float)width / 820.0f;
        const float vertical_scale = (float)height / 400.0f;
        const float landscape_scale = horizontal_scale < vertical_scale ? horizontal_scale : vertical_scale;
        render_landscape(titles, output, landscape_scale, 22.0f * landscape_scale);
        pthread_mutex_unlock(&state_mutex);
        return;
    }
    const float scale = (float)width / 400.0f;
    const float vertical_scale = (float)height / 820.0f;
    const float s = scale < vertical_scale ? scale : vertical_scale;
    const float pad = 22.0f * s;
    rectangle(pad, 28*s, 50*s, 50*s, 0xff8cf2bd);
    text_line("C+", pad + 9*s, 42*s, 20*s, 38*s, 0xff0c111b);
    text_line("CpH26NY", 84*s, 30*s, 17*s, 175*s, 0xffeff4fb);
    text_line("OPENGL ES 3.0  /  C+ PROJECT", 84*s, 55*s, 10*s, 240*s, 0xff8cf2bd);
    text_line("2026", width - 66*s, 39*s, 12*s, 48*s, 0xffffd477);
    text_line(ui_controls_mode ? "Игра" : "Что запустить?", pad, 112*s, 27*s, width - 2*pad, 0xffeff4fb);
    text_line("Каталог программ из корневого main.cp", pad, 154*s, 13*s, width - 2*pad, 0xff8d9bb0);
    text_line(ui_controls_mode ? "ДЕЙСТВИЯ" : "ПРОГРАММЫ", pad, 202*s, 11*s, width - 2*pad, 0xffffd477);

    unsigned item_count = count_lines(titles);
    if (item_count > 12) item_count = 12;
    visible_item_count = item_count;
    const float item_y = 230*s;
    const float row_step = 70*s;
    char *copy = copy_text(titles);
    if (copy != NULL) {
        unsigned index = 0;
        for (char *line = strtok(copy, "\n"); line != NULL && index < item_count; line = strtok(NULL, "\n"), ++index) {
            const float y = item_y + index * row_step;
            rectangle(pad, y, width - 2*pad, 58*s, 0xff141d2b);
            text_line(line, pad + 15*s, y + 20*s, 16*s, width - 4*pad - 60*s, 0xffeff4fb);
            text_line(">", width - 48*s, y + 18*s, 20*s, 24*s, 0xff8cf2bd);
        }
        free(copy);
    }
    float output_y = 450*s;
    const float content_y = item_y + item_count * row_step + 25*s;
    if (content_y > output_y) output_y = content_y;
    if (output_y + 155*s > height - 20*s) output_y = height - 180*s;
    text_line("ВЫВОД C+", pad, output_y, 11*s, width - 2*pad, 0xffa6b4c7);
    rectangle(pad, output_y + 24*s, width - 2*pad, 145*s, 0xff141d2b);
    if (output != NULL && *output != 0) text_line(output, pad + 13*s, output_y + 39*s, 13*s, width - 4*pad - 20*s, 0xff8cf2bd);
    else text_line("Выбери игру из списка.", pad + 13*s, output_y + 39*s, 13*s, width - 4*pad - 20*s, 0xff8d9bb0);
    text_line("MAIN.CP  >  GAME(...)  >  TEST/*.CP", pad, height - 23*s, 9*s, width - 2*pad, 0xff8d9bb0);
    pthread_mutex_unlock(&state_mutex);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeRender(JNIEnv *env, jclass type, jint width, jint height) {
    (void)env; (void)type;
    cgui_gl_render(width, height);
}

int cgui_gl_touch(float x, float y, int width, int height) {
    if (width <= 0 || height <= 0) return -1;
    if (width > height * 1.1f) {
        if (x < width * 0.04f || x > width * 0.47f) return -1;
        const float horizontal_scale = (float)width / 820.0f;
        const float vertical_scale = (float)height / 400.0f;
        const float scale = horizontal_scale < vertical_scale ? horizontal_scale : vertical_scale;
        const float local_y = y / scale;
        if (local_y < 145.0f) return -1;
        const float relative_y = local_y - 145.0f;
        const unsigned index = (unsigned)(relative_y / 53.0f);
        pthread_mutex_lock(&state_mutex);
        const unsigned count = visible_item_count;
        pthread_mutex_unlock(&state_mutex);
        if (index >= count || (relative_y - index * 53.0f) > 45.0f) return -1;
        return (int)index;
    }
    if (x < width * 0.04f || x > width * 0.96f) return -1;
    const float horizontal_scale = (float)width / 400.0f;
    const float vertical_scale = (float)height / 820.0f;
    const float scale = horizontal_scale < vertical_scale ? horizontal_scale : vertical_scale;
    const float local_y = y / scale;
    if (local_y < 230.0f) return -1;
    const unsigned index = (unsigned)((local_y - 230.0f) / 70.0f);
    pthread_mutex_lock(&state_mutex);
    const unsigned count = visible_item_count;
    pthread_mutex_unlock(&state_mutex);
    if (index >= count || ((local_y - 230.0f) - index * 70.0f) > 58.0f) return -1;
    return (int)index;
}

JNIEXPORT jint JNICALL
Java_dev_cplus_playground_GlBridge_nativeTouch(JNIEnv *env, jclass type, jfloat x, jfloat y, jint width, jint height) {
    (void)env; (void)type;
    return (jint)cgui_gl_touch(x, y, width, height);
}
