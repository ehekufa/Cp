#include <jni.h>
#include <GLES2/gl2.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define ATLAS_COLUMNS 32
#define ATLAS_CELL_W 32
#define ATLAS_CELL_H 40
#define ATLAS_WIDTH (ATLAS_COLUMNS * ATLAS_CELL_W)
#define ATLAS_HEIGHT 960

static GLuint program;
static GLuint font_texture;
static GLint position_attribute;
static GLint uv_attribute;
static GLint color_uniform;
static GLint textured_uniform;
static int screen_width;
static int screen_height;
static char *menu_titles;
static char *program_output;
static pthread_mutex_t state_mutex = PTHREAD_MUTEX_INITIALIZER;

static const char *vertex_shader_source =
    "attribute vec2 aPosition; attribute vec2 aUv; varying vec2 vUv;"
    "void main(){ gl_Position=vec4(aPosition,0.0,1.0); vUv=aUv; }";
static const char *fragment_shader_source =
    "precision mediump float; uniform vec4 uColor; uniform sampler2D uTexture;"
    "uniform float uTextured; varying vec2 vUv;"
    "void main(){ float a=mix(1.0,texture2D(uTexture,vUv).a,uTextured);"
    "gl_FragColor=vec4(uColor.rgb,uColor.a*a); }";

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
    const size_t size = strlen(utf) + 1;
    char *copy = (char *)malloc(size);
    if (copy != NULL) memcpy(copy, utf, size);
    (*env)->ReleaseStringUTFChars(env, value, utf);
    return copy;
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

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSurfaceCreated(JNIEnv *env, jclass type, jintArray atlas) {
    (void)type;
    GLuint vertex = compile_shader(GL_VERTEX_SHADER, vertex_shader_source);
    GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, fragment_shader_source);
    if (vertex == 0 || fragment == 0) return;
    program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) { glDeleteProgram(program); program = 0; return; }
    position_attribute = glGetAttribLocation(program, "aPosition");
    uv_attribute = glGetAttribLocation(program, "aUv");
    color_uniform = glGetUniformLocation(program, "uColor");
    textured_uniform = glGetUniformLocation(program, "uTextured");

    const jsize count = (*env)->GetArrayLength(env, atlas);
    if (count != ATLAS_WIDTH * ATLAS_HEIGHT) return;
    jint *pixels = (*env)->GetIntArrayElements(env, atlas, NULL);
    if (pixels == NULL) return;
    uint8_t *alpha = (uint8_t *)malloc((size_t)count);
    if (alpha != NULL) {
        for (jsize i = 0; i < count; ++i) alpha[i] = (uint8_t)(((uint32_t)pixels[i]) >> 24);
        glGenTextures(1, &font_texture);
        glBindTexture(GL_TEXTURE_2D, font_texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, ATLAS_WIDTH, ATLAS_HEIGHT, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha);
        free(alpha);
    }
    (*env)->ReleaseIntArrayElements(env, atlas, pixels, JNI_ABORT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetState(JNIEnv *env, jclass type, jstring titles, jstring output) {
    (void)type;
    char *new_titles = copy_jstring(env, titles);
    char *new_output = copy_jstring(env, output);
    pthread_mutex_lock(&state_mutex);
    free(menu_titles);
    free(program_output);
    menu_titles = new_titles;
    program_output = new_output;
    pthread_mutex_unlock(&state_mutex);
}

static void submit_quad(float x, float y, float width, float height,
                        float u0, float v0, float u1, float v1, int textured, uint32_t color) {
    const GLfloat x0 = 2.0f * x / (float)screen_width - 1.0f;
    const GLfloat x1 = 2.0f * (x + width) / (float)screen_width - 1.0f;
    const GLfloat y0 = 1.0f - 2.0f * y / (float)screen_height;
    const GLfloat y1 = 1.0f - 2.0f * (y + height) / (float)screen_height;
    const GLfloat vertices[] = {
        x0,y0,u0,v0, x0,y1,u0,v1, x1,y1,u1,v1,
        x0,y0,u0,v0, x1,y1,u1,v1, x1,y0,u1,v0
    };
    const GLfloat rgba[] = {
        ((color >> 16) & 255) / 255.0f,
        ((color >> 8) & 255) / 255.0f,
        (color & 255) / 255.0f,
        ((color >> 24) & 255) / 255.0f
    };
    glUniform4fv(color_uniform, 1, rgba);
    glUniform1f(textured_uniform, textured ? 1.0f : 0.0f);
    glVertexAttribPointer((GLuint)position_attribute, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), vertices);
    glVertexAttribPointer((GLuint)uv_attribute, 2, GL_FLOAT, GL_FALSE, 4 * (GLsizei)sizeof(GLfloat), vertices + 2);
    glEnableVertexAttribArray((GLuint)position_attribute);
    glEnableVertexAttribArray((GLuint)uv_attribute);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

static void rectangle(float x, float y, float width, float height, uint32_t color) {
    submit_quad(x, y, width, height, 0, 0, 0, 0, 0, color);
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

static void text_line(const char *text, float x, float y, float size, float max_width, uint32_t color) {
    const unsigned char *cursor = (const unsigned char *)text;
    const float advance = size * 0.66f;
    const float glyph_width = size * 0.86f;
    const float glyph_height = size * 1.12f;
    float origin_x = x;
    while (*cursor != 0) {
        unsigned cp = utf8_next(&cursor);
        if (cp == '\n') { x = origin_x; y += size * 1.35f; continue; }
        if (x + advance > origin_x + max_width) { x = origin_x; y += size * 1.35f; }
        const unsigned index = glyph_index(cp);
        const unsigned row = index / ATLAS_COLUMNS;
        const unsigned column = index % ATLAS_COLUMNS;
        const float left = (float)(column * ATLAS_CELL_W) / ATLAS_WIDTH;
        const float right = (float)((column + 1) * ATLAS_CELL_W) / ATLAS_WIDTH;
        const float top = (float)(row * ATLAS_CELL_H) / ATLAS_HEIGHT;
        const float bottom = (float)((row + 1) * ATLAS_CELL_H) / ATLAS_HEIGHT;
        submit_quad(x, y, glyph_width, glyph_height, left, 1.0f - top, right, 1.0f - bottom, 1, color);
        x += advance;
    }
}

static unsigned count_lines(const char *text) {
    if (text == NULL || *text == 0) return 0;
    unsigned lines = 1;
    for (const char *p = text; *p; ++p) if (*p == '\n') ++lines;
    return lines;
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeRender(JNIEnv *env, jclass type, jint width, jint height) {
    (void)env; (void)type;
    if (width <= 0 || height <= 0 || program == 0) return;
    screen_width = width;
    screen_height = height;
    glViewport(0, 0, width, height);
    glClearColor(12.0f/255.0f, 17.0f/255.0f, 27.0f/255.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(program);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, font_texture);
    glUniform1i(glGetUniformLocation(program, "uTexture"), 0);

    pthread_mutex_lock(&state_mutex);
    const char *titles = menu_titles != NULL ? menu_titles : "";
    const char *output = program_output != NULL ? program_output : "";
    const float scale = (float)width / 400.0f;
    const float vertical_scale = (float)height / 820.0f;
    const float s = scale < vertical_scale ? scale : vertical_scale;
    const float pad = 22.0f * s;
    rectangle(pad, 28*s, 50*s, 50*s, 0xff8cf2bd);
    text_line("C+", pad + 9*s, 42*s, 20*s, 38*s, 0xff0c111b);
    text_line("CpH26NY", 84*s, 30*s, 17*s, 175*s, 0xffeff4fb);
    text_line("OPENGL ES 2.0  /  C+ PROJECT", 84*s, 55*s, 10*s, 240*s, 0xff8cf2bd);
    text_line("2026", width - 66*s, 39*s, 12*s, 48*s, 0xffffd477);
    text_line("Что запустить?", pad, 112*s, 27*s, width - 2*pad, 0xffeff4fb);
    text_line("Каталог программ из корневого main.cp", pad, 154*s, 13*s, width - 2*pad, 0xff8d9bb0);
    text_line("ПРОГРАММЫ", pad, 202*s, 11*s, width - 2*pad, 0xffffd477);

    unsigned item_count = count_lines(titles);
    if (item_count > 12) item_count = 12;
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

JNIEXPORT jint JNICALL
Java_dev_cplus_playground_GlBridge_nativeTouch(JNIEnv *env, jclass type, jfloat x, jfloat y, jint width, jint height) {
    (void)env; (void)type;
    if (width <= 0 || height <= 0 || x < width * 0.04f || x > width * 0.96f) return -1;
    const float scale = (float)width / 400.0f < (float)height / 820.0f ? (float)width / 400.0f : (float)height / 820.0f;
    const float local_y = y / scale;
    if (local_y < 230.0f) return -1;
    const unsigned index = (unsigned)((local_y - 230.0f) / 70.0f);
    if (index >= 12 || ((local_y - 230.0f) - index * 70.0f) > 58.0f) return -1;
    return (jint)index;
}
