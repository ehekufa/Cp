#include <jni.h>
#include <GLES3/gl3.h>
#include <math.h>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>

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
static float glyph_advances[703];
static GLfloat *text_vertices;
static size_t text_vertices_capacity;
static size_t text_vertices_used;
static GLint position_attribute;
static GLint uv_attribute;
static GLint coverage_attribute;
static GLint color_uniform;
static GLint texture_uniform;
static GLint text_mode_uniform;
static GLint image_mode_uniform;
static int screen_width;
static int screen_height;
static char *menu_titles;
static char *program_output;
static unsigned visible_item_count;
static int ui_controls_mode;
static int ui_tab;
static int demo_home = 1;
static int selected_nav;
static int ui_filter;
static int dark_theme;
static unsigned visible_entry_indices[12];
static float demo_scroll_y;
static int demo_category;
static int demo_previous_category;
static int demo_banner_visible = 1;
static int demo_notifications = 1;
static int demo_autosave;
static int demo_snack_visible;
static int demo_dialog_visible;
static int demo_contact_count;
static int demo_progress = 40;
static char demo_snack_text[160] = "";
static char demo_input_text[160] = "";
static char demo_previous_input[160] = "";
static unsigned demo_snack_action;
static uint64_t demo_snack_deadline_ms;
static pthread_mutex_t state_mutex = PTHREAD_MUTEX_INITIALIZER;

#define SNAKE_COLUMNS 18
#define SNAKE_ROWS 20
#define SNAKE_MAX_CELLS (SNAKE_COLUMNS * SNAKE_ROWS)
#define SNAKE_UP 0
#define SNAKE_RIGHT 1
#define SNAKE_DOWN 2
#define SNAKE_LEFT 3
typedef struct { int x; int y; } SnakeCell;
typedef struct { float left; float top; float right; float bottom; } UiRect;
static int snake_mode;
static SnakeCell snake_body[SNAKE_MAX_CELLS];
static int snake_length;
static int snake_food_x;
static int snake_food_y;
static int snake_direction;
static int snake_next_direction;
static int snake_score;
static int snake_game_over;
static int snake_waiting;
static int snake_rng = 0x5f3759df;
static int snake_touch_active;
static float snake_touch_x;
static float snake_touch_y;
static float snake_scale = 1.0f;
static UiRect snake_menu_bounds;
static UiRect snake_dpad_bounds[4];
static uint64_t snake_last_tick_ms;
#define MAX_GAME_IMAGES 128
typedef struct { GLuint texture; int x; int y; int width; int height; } CguiImage;
static CguiImage game_images[MAX_GAME_IMAGES];
static unsigned game_image_count;

static const char *vertex_shader_source =
    "#version 300 es\n"
    "in vec2 aPosition; in vec2 aUV; in float aCoverage;"
    "out vec2 vUV; out float vCoverage;"
    "void main(){ gl_Position=vec4(aPosition,0.0,1.0); vUV=aUV; vCoverage=aCoverage; }";
static const char *fragment_shader_source =
    "#version 300 es\nprecision mediump float; uniform vec4 uColor; uniform sampler2D uFont;"
    "uniform float uTextMode; uniform float uImageMode; in vec2 vUV; in float vCoverage; out vec4 fragColor;"
    "void main(){ vec4 sampleColor=texture(uFont,vUV); vec4 solid=vec4(uColor.rgb,uColor.a*vCoverage*mix(1.0,sampleColor.a,uTextMode));"
    "fragColor=mix(solid,sampleColor*uColor*vCoverage,uImageMode); }";

static uint32_t themed_color(uint32_t color) {
    if (!dark_theme) return color;
    const uint32_t alpha = color & 0xff000000u;
    switch (color & 0x00ffffffu) {
        case 0x00fef7ffu: return alpha | 0x00141218u;
        case 0x00f3edf7u: return alpha | 0x00211f26u;
        case 0x00ece6f0u: return alpha | 0x002b2930u;
        case 0x00eaddffu: return alpha | 0x004f378bu;
        case 0x00e8def8u: return alpha | 0x004a4458u;
        case 0x006750a4u: return alpha | 0x00d0bcffu;
        case 0x0021005du: return alpha | 0x00eaddffu;
        case 0x001d1b20u: return alpha | 0x00e6e0e9u;
        case 0x0049454fu: return alpha | 0x00cac4d0u;
        case 0x00625b71u: return alpha | 0x00ccc2dcu;
        case 0x007d5260u: return alpha | 0x00efb8c8u;
        case 0x0079747eu: return alpha | 0x00938f99u;
        case 0x001d192bu: return alpha | 0x00e8def8u;
        case 0x00e1dae5u: return alpha | 0x0049454fu;
        case 0x008069b5u: return alpha | 0x00d0bcffu;
        case 0x00ffffffu: return alpha | 0x00381e72u;
        default: return color;
    }
}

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
        int advance_width = 0, left_side_bearing = 0;
        stbtt_GetCodepointHMetrics(&font, (int)cp, &advance_width, &left_side_bearing);
        (void)left_side_bearing;
        glyph_advances[index] = (float)advance_width * scale / 28.0f;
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
    memset(game_images, 0, sizeof(game_images));
    game_image_count = 0;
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
    image_mode_uniform = glGetUniformLocation(program, "uImageMode");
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

static uint64_t monotonic_milliseconds(void) {
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return 0;
    return (uint64_t)now.tv_sec * 1000u + (uint64_t)now.tv_nsec / 1000000u;
}

static unsigned snake_random(void) {
    unsigned value = (unsigned)snake_rng;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    snake_rng = (int)value;
    return value;
}

static void snake_place_food(void) {
    int free_cells[SNAKE_MAX_CELLS];
    int count = 0;
    for (int y = 0; y < SNAKE_ROWS; ++y) {
        for (int x = 0; x < SNAKE_COLUMNS; ++x) {
            int occupied = 0;
            for (int i = 0; i < snake_length; ++i) {
                if (snake_body[i].x == x && snake_body[i].y == y) { occupied = 1; break; }
            }
            if (!occupied) free_cells[count++] = y * SNAKE_COLUMNS + x;
        }
    }
    if (count == 0) { snake_game_over = 1; return; }
    const int cell = free_cells[snake_random() % (unsigned)count];
    snake_food_x = cell % SNAKE_COLUMNS;
    snake_food_y = cell / SNAKE_COLUMNS;
}

static void snake_reset(void) {
    snake_length = 3;
    const int y = SNAKE_ROWS / 2;
    snake_body[0] = (SnakeCell){SNAKE_COLUMNS / 2, y};
    snake_body[1] = (SnakeCell){SNAKE_COLUMNS / 2 - 1, y};
    snake_body[2] = (SnakeCell){SNAKE_COLUMNS / 2 - 2, y};
    snake_direction = SNAKE_RIGHT;
    snake_next_direction = SNAKE_RIGHT;
    snake_score = 0;
    snake_game_over = 0;
    snake_waiting = 1;
    snake_place_food();
    snake_last_tick_ms = monotonic_milliseconds();
}

static void snake_turn(int requested) {
    if (snake_game_over || requested < SNAKE_UP || requested > SNAKE_LEFT) return;
    if (snake_waiting) { snake_direction = requested; snake_next_direction = requested; snake_waiting = 0; return; }
    static const int dx[] = {0, 1, 0, -1};
    static const int dy[] = {-1, 0, 1, 0};
    if (dx[snake_direction] + dx[requested] == 0 && dy[snake_direction] + dy[requested] == 0) return;
    snake_next_direction = requested;
    snake_waiting = 0;
}

void cgui_gl_set_game_mode(int enabled) {
    pthread_mutex_lock(&state_mutex);
    snake_mode = enabled != 0;
    snake_touch_active = 0;
    if (snake_mode) snake_reset();
    pthread_mutex_unlock(&state_mutex);
}

int cgui_gl_game_touch(int action, float x, float y, int width, int height) {
    if (width <= 0 || height <= 0) return 0;
    pthread_mutex_lock(&state_mutex);
    if (!snake_mode) { pthread_mutex_unlock(&state_mutex); return 0; }
    const float logical_x = x / snake_scale;
    const float logical_y = y / snake_scale;
    if (action == 0) {
        snake_touch_active = 1;
        snake_touch_x = logical_x;
        snake_touch_y = logical_y;
        pthread_mutex_unlock(&state_mutex);
        return 1;
    }
    if (action == 3) { snake_touch_active = 0; pthread_mutex_unlock(&state_mutex); return 1; }
    if (action != 1 || !snake_touch_active) { pthread_mutex_unlock(&state_mutex); return 1; }
    snake_touch_active = 0;
    if (logical_x >= snake_menu_bounds.left && logical_x <= snake_menu_bounds.right &&
        logical_y >= snake_menu_bounds.top && logical_y <= snake_menu_bounds.bottom) {
        pthread_mutex_unlock(&state_mutex);
        return -2;
    }
    for (int direction = 0; direction < 4; ++direction) {
        const UiRect bounds = snake_dpad_bounds[direction];
        if (logical_x >= bounds.left && logical_x <= bounds.right && logical_y >= bounds.top && logical_y <= bounds.bottom) {
            snake_turn(direction);
            pthread_mutex_unlock(&state_mutex);
            return 1;
        }
    }
    const float dx = logical_x - snake_touch_x;
    const float dy = logical_y - snake_touch_y;
    if ((dx > 24.0f || dx < -24.0f || dy > 24.0f || dy < -24.0f)) {
        if (dx > 24.0f || dx < -24.0f) snake_turn(dx > 0 ? SNAKE_RIGHT : SNAKE_LEFT);
        else snake_turn(dy > 0 ? SNAKE_DOWN : SNAKE_UP);
    } else if (snake_game_over) {
        snake_reset();
    } else if (snake_waiting) {
        snake_waiting = 0;
        snake_last_tick_ms = monotonic_milliseconds();
    }
    pthread_mutex_unlock(&state_mutex);
    return 1;
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetGameMode(JNIEnv *env, jclass type, jboolean enabled) {
    (void)env; (void)type;
    cgui_gl_set_game_mode(enabled ? 1 : 0);
}

JNIEXPORT jint JNICALL
Java_dev_cplus_playground_GlBridge_nativeGameTouch(JNIEnv *env, jclass type, jint action, jfloat x, jfloat y, jint width, jint height) {
    (void)env; (void)type;
    return (jint)cgui_gl_game_touch(action, x, y, width, height);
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

void cgui_gl_set_tab(int tab) {
    pthread_mutex_lock(&state_mutex);
    if (tab >= 0 && tab <= 2) {
        selected_nav = tab;
        demo_home = tab == 0;
        if (tab == 1) ui_tab = 0;
        else if (tab == 2) ui_tab = 2;
        demo_scroll_y = 0.0f;
    }
    pthread_mutex_unlock(&state_mutex);
}

void cgui_gl_set_filter(int filter) {
    pthread_mutex_lock(&state_mutex);
    if (filter >= 0 && filter <= 2) ui_filter = filter;
    pthread_mutex_unlock(&state_mutex);
}

void cgui_gl_toggle_theme(void) {
    pthread_mutex_lock(&state_mutex);
    dark_theme = !dark_theme;
    pthread_mutex_unlock(&state_mutex);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetDemoInput(JNIEnv *env, jclass type, jstring value) {
    (void)type;
    char *copy = copy_jstring(env, value);
    pthread_mutex_lock(&state_mutex);
    (void)snprintf(demo_input_text, sizeof(demo_input_text), "%s", copy != NULL ? copy : "");
    pthread_mutex_unlock(&state_mutex);
    free(copy);
}

JNIEXPORT jstring JNICALL
Java_dev_cplus_playground_GlBridge_nativeGetDemoInput(JNIEnv *env, jclass type) {
    (void)type;
    pthread_mutex_lock(&state_mutex);
    const jstring result = (*env)->NewStringUTF(env, demo_input_text);
    pthread_mutex_unlock(&state_mutex);
    return result;
}

void cgui_gl_scroll(float delta_pixels, int width, int height) {
    if (width <= 0 || height <= 0) return;
    const int landscape = width > height * 1.1f;
    const float horizontal_scale = (float)width / (landscape ? 820.0f : 400.0f);
    const float vertical_scale = (float)height / (landscape ? 400.0f : 820.0f);
    const float scale = horizontal_scale < vertical_scale ? horizontal_scale : vertical_scale;
    if (scale <= 0.0f) return;
    pthread_mutex_lock(&state_mutex);
    if (demo_home) {
        demo_scroll_y -= delta_pixels / scale;
        if (demo_scroll_y < 0.0f) demo_scroll_y = 0.0f;
        if (demo_scroll_y > 760.0f) demo_scroll_y = 760.0f;
    }
    pthread_mutex_unlock(&state_mutex);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeScroll(JNIEnv *env, jclass type, jfloat delta, jint width, jint height) {
    (void)env; (void)type;
    cgui_gl_scroll(delta, width, height);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetFilter(JNIEnv *env, jclass type, jint filter) {
    (void)env; (void)type;
    cgui_gl_set_filter((int)filter);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeToggleTheme(JNIEnv *env, jclass type) {
    (void)env; (void)type;
    cgui_gl_toggle_theme();
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetTab(JNIEnv *env, jclass type, jint tab) {
    (void)env; (void)type;
    cgui_gl_set_tab((int)tab);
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
    color = themed_color(color);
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
    glUniform1f(image_mode_uniform, 0.0f);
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

void cgui_gl_clear_images(void) {
    for (unsigned i = 0; i < game_image_count; ++i) {
        if (game_images[i].texture != 0) glDeleteTextures(1, &game_images[i].texture);
    }
    memset(game_images, 0, sizeof(game_images));
    game_image_count = 0;
}

int cgui_gl_set_image(int x, int y, int width, int height, int bitmap_width, int bitmap_height, const uint32_t *pixels) {
    GLint max_texture_size = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max_texture_size);
    if (pixels == NULL || width <= 0 || height <= 0 || bitmap_width <= 0 || bitmap_height <= 0 ||
        bitmap_width > max_texture_size || bitmap_height > max_texture_size || game_image_count >= MAX_GAME_IMAGES) return -1;
    const size_t count = (size_t)bitmap_width * (size_t)bitmap_height;
    if (count > 16u * 1024u * 1024u) return -1;
    uint8_t *rgba = (uint8_t *)malloc(count * 4u);
    if (rgba == NULL) return -1;
    for (size_t i = 0; i < count; ++i) {
        const uint32_t pixel = pixels[i];
        rgba[i * 4u] = (uint8_t)((pixel >> 16) & 0xffu);
        rgba[i * 4u + 1u] = (uint8_t)((pixel >> 8) & 0xffu);
        rgba[i * 4u + 2u] = (uint8_t)(pixel & 0xffu);
        rgba[i * 4u + 3u] = (uint8_t)((pixel >> 24) & 0xffu);
    }
    CguiImage image = {0};
    image.x = x; image.y = y; image.width = width; image.height = height;
    glGenTextures(1, &image.texture);
    glBindTexture(GL_TEXTURE_2D, image.texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, bitmap_width, bitmap_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    const GLenum upload_error = glGetError();
    glBindTexture(GL_TEXTURE_2D, 0);
    free(rgba);
    if (image.texture == 0 || upload_error != GL_NO_ERROR) {
        if (image.texture != 0) glDeleteTextures(1, &image.texture);
        return -1;
    }
    game_images[game_image_count++] = image;
    return 0;
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeClearImages(JNIEnv *env, jclass type) {
    (void)env; (void)type;
    cgui_gl_clear_images();
}

JNIEXPORT jint JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetImage(JNIEnv *env, jclass type, jint x, jint y, jint width, jint height,
                                                    jint bitmap_width, jint bitmap_height, jintArray pixels) {
    (void)type;
    if (pixels == NULL || bitmap_width <= 0 || bitmap_height <= 0) return -1;
    const jsize length = (*env)->GetArrayLength(env, pixels);
    const int64_t expected = (int64_t)bitmap_width * (int64_t)bitmap_height;
    if (expected <= 0 || expected > 16 * 1024 * 1024 || length < expected) return -1;
    jint *data = (*env)->GetIntArrayElements(env, pixels, NULL);
    if (data == NULL) return -1;
    const int result = cgui_gl_set_image(x, y, width, height, bitmap_width, bitmap_height, (const uint32_t *)data);
    (*env)->ReleaseIntArrayElements(env, pixels, data, JNI_ABORT);
    return (jint)result;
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

static float glyph_advance_for_codepoint(unsigned cp, float size) {
    const unsigned index = glyph_index(cp);
    const float em_advance = glyph_advances[index];
    return size * (em_advance > 0.0f ? em_advance : 0.56f);
}

static float measure_text_width(const char *text, float size) {
    if (text == NULL) return 0.0f;
    const unsigned char *cursor = (const unsigned char *)text;
    float current = 0.0f, maximum = 0.0f;
    while (*cursor != 0) {
        const unsigned cp = utf8_next(&cursor);
        if (cp == '\n') {
            if (current > maximum) maximum = current;
            current = 0.0f;
        } else current += glyph_advance_for_codepoint(cp, size);
    }
    return current > maximum ? current : maximum;
}

static void text_line(const char *text, float x, float y, float size, float max_width, uint32_t color) {
    if (text == NULL || font_alpha == NULL || screen_width <= 0 || screen_height <= 0) return;
    color = themed_color(color);
    const unsigned char *cursor = (const unsigned char *)text;
    const float glyph_width = size * 0.86f;
    const float glyph_height = size * 1.12f;
    const float origin_x = x;
    text_vertices_used = 0;
    while (*cursor != 0) {
        const unsigned cp = utf8_next(&cursor);
        if (cp == '\n') { x = origin_x; y += size * 1.35f; continue; }
        const float advance = glyph_advance_for_codepoint(cp, size);
        if (x > origin_x && x + advance > origin_x + max_width) { x = origin_x; y += size * 1.35f; }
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
    glUniform1f(image_mode_uniform, 0.0f);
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

static void render_images(float scale) {
    const GLfloat white[] = {1.0f, 1.0f, 1.0f, 1.0f};
    const GLfloat stride = 5.0f * (GLfloat)sizeof(GLfloat);
    for (unsigned i = 0; i < game_image_count; ++i) {
        const CguiImage *image = &game_images[i];
        const GLfloat x0 = 2.0f * (float)image->x * scale / (float)screen_width - 1.0f;
        const GLfloat x1 = 2.0f * ((float)image->x + image->width) * scale / (float)screen_width - 1.0f;
        const GLfloat y0 = 1.0f - 2.0f * (float)image->y * scale / (float)screen_height;
        const GLfloat y1 = 1.0f - 2.0f * ((float)image->y + image->height) * scale / (float)screen_height;
        const GLfloat vertices[] = {
            x0,y0,0,0,1, x0,y1,0,1,1, x1,y1,1,1,1,
            x0,y0,0,0,1, x1,y1,1,1,1, x1,y0,1,0,1
        };
        glUniform4fv(color_uniform, 1, white);
        glUniform1f(text_mode_uniform, 0.0f);
        glUniform1f(image_mode_uniform, 1.0f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, image->texture);
        glVertexAttribPointer((GLuint)position_attribute, 2, GL_FLOAT, GL_FALSE, (GLsizei)stride, vertices);
        glVertexAttribPointer((GLuint)uv_attribute, 2, GL_FLOAT, GL_FALSE, (GLsizei)stride, vertices + 2);
        glVertexAttribPointer((GLuint)coverage_attribute, 1, GL_FLOAT, GL_FALSE, (GLsizei)stride, vertices + 4);
        glEnableVertexAttribArray((GLuint)position_attribute);
        glEnableVertexAttribArray((GLuint)uv_attribute);
        glEnableVertexAttribArray((GLuint)coverage_attribute);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    glUniform1f(image_mode_uniform, 0.0f);
    glBindTexture(GL_TEXTURE_2D, font_texture);
}

static void rounded_rectangle(float x, float y, float width, float height, float radius, uint32_t color) {
    color = themed_color(color);
    if (width <= 0.0f || height <= 0.0f) return;
    if (radius <= 0.5f || screen_width <= 0 || screen_height <= 0) {
        rectangle(x, y, width, height, color);
        return;
    }
    const float max_radius = (width < height ? width : height) * 0.5f;
    if (radius > max_radius) radius = max_radius;
    enum { ARC_STEPS = 12, MAX_VERTICES = 4 * (ARC_STEPS + 1) + 2 };
    GLfloat vertices[MAX_VERTICES * 5];
    size_t count = 0;
    const float center_x = x + width * 0.5f;
    const float center_y = y + height * 0.5f;
    vertices[count * 5] = 2.0f * center_x / (float)screen_width - 1.0f;
    vertices[count * 5 + 1] = 1.0f - 2.0f * center_y / (float)screen_height;
    vertices[count * 5 + 2] = 0.0f; vertices[count * 5 + 3] = 0.0f; vertices[count * 5 + 4] = 1.0f;
    ++count;
    const float corner_x[] = {x + width - radius, x + width - radius, x + radius, x + radius};
    const float corner_y[] = {y + radius, y + height - radius, y + height - radius, y + radius};
    const float start_angle[] = {-90.0f, 0.0f, 90.0f, 180.0f};
    for (int corner = 0; corner < 4; ++corner) {
        for (int step = 0; step <= ARC_STEPS; ++step) {
            const float angle = (start_angle[corner] + 90.0f * (float)step / ARC_STEPS) * 0.017453292519943295f;
            const float px = corner_x[corner] + cosf(angle) * radius;
            const float py = corner_y[corner] + sinf(angle) * radius;
            vertices[count * 5] = 2.0f * px / (float)screen_width - 1.0f;
            vertices[count * 5 + 1] = 1.0f - 2.0f * py / (float)screen_height;
            vertices[count * 5 + 2] = 0.0f; vertices[count * 5 + 3] = 0.0f; vertices[count * 5 + 4] = 1.0f;
            ++count;
        }
    }
    memcpy(vertices + count * 5, vertices + 5, 5 * sizeof(GLfloat));
    ++count;
    const GLfloat rgba[] = {
        ((color >> 16) & 255) / 255.0f, ((color >> 8) & 255) / 255.0f,
        (color & 255) / 255.0f, ((color >> 24) & 255) / 255.0f
    };
    glUniform4fv(color_uniform, 1, rgba);
    glUniform1f(text_mode_uniform, 0.0f);
    glUniform1f(image_mode_uniform, 0.0f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, font_texture);
    const GLsizei stride = 5 * (GLsizei)sizeof(GLfloat);
    glVertexAttribPointer((GLuint)position_attribute, 2, GL_FLOAT, GL_FALSE, stride, vertices);
    glVertexAttribPointer((GLuint)uv_attribute, 2, GL_FLOAT, GL_FALSE, stride, vertices + 2);
    glVertexAttribPointer((GLuint)coverage_attribute, 1, GL_FLOAT, GL_FALSE, stride, vertices + 4);
    glEnableVertexAttribArray((GLuint)position_attribute);
    glEnableVertexAttribArray((GLuint)uv_attribute);
    glEnableVertexAttribArray((GLuint)coverage_attribute);
    glDrawArrays(GL_TRIANGLE_FAN, 0, (GLsizei)count);
}

static void draw_centered_text(const char *text, float center_x, float baseline_y, float size, float max_width, uint32_t color) {
    if (text == NULL) return;
    float width = measure_text_width(text, size);
    if (width > max_width) width = max_width;
    text_line(text, center_x - width / 2.0f, baseline_y, size, max_width, color);
}

static void snake_tick(void) {
    const uint64_t now = monotonic_milliseconds();
    if (snake_waiting) { snake_last_tick_ms = now; return; }
    if (snake_last_tick_ms == 0) { snake_last_tick_ms = now; return; }
    if (now - snake_last_tick_ms < 145u) return;
    if (now - snake_last_tick_ms > 700u) snake_last_tick_ms = now - 145u;
    snake_last_tick_ms += 145u;
    if (snake_game_over) return;
    snake_direction = snake_next_direction;
    static const int dx[] = {0, 1, 0, -1};
    static const int dy[] = {-1, 0, 1, 0};
    const SnakeCell head = snake_body[0];
    const SnakeCell next = {head.x + dx[snake_direction], head.y + dy[snake_direction]};
    if (next.x < 0 || next.x >= SNAKE_COLUMNS || next.y < 0 || next.y >= SNAKE_ROWS) { snake_game_over = 1; return; }
    const int grow = next.x == snake_food_x && next.y == snake_food_y;
    const int check_count = snake_length - (grow ? 0 : 1);
    for (int i = 0; i < check_count; ++i) {
        if (snake_body[i].x == next.x && snake_body[i].y == next.y) { snake_game_over = 1; return; }
    }
    if (grow && snake_length < SNAKE_MAX_CELLS) ++snake_length;
    for (int i = snake_length - 1; i > 0; --i) snake_body[i] = snake_body[i - 1];
    snake_body[0] = next;
    if (grow) { ++snake_score; snake_place_food(); }
}

static void render_snake(float width, float height, float scale) {
    snake_tick();
    const float logical_width = width / scale;
    const float logical_height = height / scale;
    snake_scale = scale;
    const uint32_t surface = 0xfffef7ff;
    const uint32_t surface_container = 0xfff3edf7;
    const uint32_t surface_high = 0xffece6f0;
    const uint32_t on_surface = 0xff1d1b20;
    const uint32_t on_variant = 0xff49454f;
    const uint32_t primary = 0xff6750a4;
    const uint32_t primary_container = 0xffeaddff;
    const uint32_t on_primary_container = 0xff21005d;
    const uint32_t tertiary = 0xff7d5260;
    const uint32_t background = themed_color(surface);
    glClearColor(((background >> 16) & 255)/255.0f, ((background >> 8) & 255)/255.0f, (background & 255)/255.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    const float pad = 16.0f;
    rectangle(0, 0, width, 64.0f * scale, surface_container);
    text_line("C+", pad * scale, 20.0f * scale, 23.0f * scale, 42.0f * scale, primary);
    text_line("Змейка", 66.0f * scale, 20.0f * scale, 21.0f * scale, (logical_width - 170.0f) * scale, on_surface);
    snake_menu_bounds = (UiRect){logical_width - 88.0f, 13.0f, logical_width - 14.0f, 51.0f};
    rounded_rectangle(snake_menu_bounds.left * scale, snake_menu_bounds.top * scale,
                      (snake_menu_bounds.right - snake_menu_bounds.left) * scale,
                      (snake_menu_bounds.bottom - snake_menu_bounds.top) * scale, 19.0f * scale, primary_container);
    draw_centered_text("ИГРЫ", (snake_menu_bounds.left + snake_menu_bounds.right) * 0.5f * scale, 37.0f * scale, 12.0f * scale, 70.0f * scale, on_primary_container);

    rounded_rectangle(pad * scale, 76.0f * scale, (logical_width - pad * 2) * scale, 52.0f * scale, 20.0f * scale, surface_container);
    text_line("СЧЁТ", (pad + 16.0f) * scale, 91.0f * scale, 11.0f * scale, 72.0f * scale, on_variant);
    char score[32];
    (void)snprintf(score, sizeof(score), "%d", snake_score);
    text_line(score, (pad + 16.0f) * scale, 107.0f * scale, 18.0f * scale, 75.0f * scale, primary);
    text_line("Свайпай или нажимай стрелки", (pad + 115.0f) * scale, 96.0f * scale, 12.0f * scale, (logical_width - pad * 2 - 130.0f) * scale, on_variant);

    const float top = 145.0f;
    const float available_height = logical_height - top - 205.0f;
    const float available_width = logical_width - pad * 2.0f;
    float cell = available_width / SNAKE_COLUMNS;
    if (available_height / SNAKE_ROWS < cell) cell = available_height / SNAKE_ROWS;
    if (cell < 8.0f) cell = 8.0f;
    const float board_width = cell * SNAKE_COLUMNS;
    const float board_height = cell * SNAKE_ROWS;
    const float board_x = (logical_width - board_width) * 0.5f;
    float board_y = top + (available_height - board_height) * 0.5f;
    if (board_y < 138.0f) board_y = 138.0f;
    rounded_rectangle(board_x * scale, board_y * scale, board_width * scale, board_height * scale, 22.0f * scale, surface_high);
    for (int col = 1; col < SNAKE_COLUMNS; ++col)
        rectangle((board_x + col * cell) * scale, board_y * scale, 0.7f * scale, board_height * scale, 0xffe1dae5);
    for (int row = 1; row < SNAKE_ROWS; ++row)
        rectangle(board_x * scale, (board_y + row * cell) * scale, board_width * scale, 0.7f * scale, 0xffe1dae5);

    const float food_inset = cell * 0.19f;
    rounded_rectangle((board_x + snake_food_x * cell + food_inset) * scale,
                      (board_y + snake_food_y * cell + food_inset) * scale,
                      (cell - food_inset * 2) * scale, (cell - food_inset * 2) * scale,
                      cell * 0.32f * scale, tertiary);
    for (int i = snake_length - 1; i >= 0; --i) {
        const float inset = cell * (i == 0 ? 0.08f : 0.14f);
        const uint32_t color = i == 0 ? primary : 0xff8069b5;
        const float segment_x = (board_x + snake_body[i].x * cell + inset) * scale;
        const float segment_y = (board_y + snake_body[i].y * cell + inset) * scale;
        const float segment_size = (cell - inset * 2) * scale;
        if (i == 0) rounded_rectangle(segment_x, segment_y, segment_size, segment_size, cell * 0.28f * scale, color);
        else rectangle(segment_x, segment_y, segment_size, segment_size, color);
    }

    const float button = 54.0f;
    const float gap = 8.0f;
    const float cx = logical_width * 0.5f;
    const float cy = logical_height - 76.0f;
    const float button_x[] = {cx - button/2, cx + gap, cx - button/2, cx - button - gap};
    const float button_y[] = {cy - button - gap, cy - button/2, cy, cy - button/2};
    const char *arrows[] = {"^", ">", "v", "<"};
    for (int direction = 0; direction < 4; ++direction) {
        snake_dpad_bounds[direction] = (UiRect){button_x[direction], button_y[direction], button_x[direction] + button, button_y[direction] + button};
        const uint32_t fill = direction == snake_next_direction && !snake_game_over ? primary_container : surface_high;
        const uint32_t ink = direction == snake_next_direction && !snake_game_over ? on_primary_container : primary;
        rounded_rectangle(button_x[direction] * scale, button_y[direction] * scale, button * scale, button * scale, 18.0f * scale, fill);
        draw_centered_text(arrows[direction], (button_x[direction] + button/2) * scale, (button_y[direction] + 34.0f) * scale, 27.0f * scale, button * scale, ink);
    }

    if (snake_game_over || snake_waiting) {
        const float card_width = logical_width < 392.0f ? logical_width - pad * 2.0f : 360.0f;
        const float card_height = 116.0f;
        const float card_x = (logical_width - card_width) * 0.5f;
        const float card_y = logical_height * 0.5f - card_height * 0.5f;
        rounded_rectangle(board_x * scale, board_y * scale, board_width * scale, board_height * scale,
                          22.0f * scale, 0x66fef7ff);
        rounded_rectangle(card_x * scale, card_y * scale, card_width * scale, card_height * scale,
                          26.0f * scale, primary_container);
        draw_centered_text(snake_game_over ? "ИГРА ОКОНЧЕНА" : "СВАЙПНИ, ЧТОБЫ НАЧАТЬ",
                           logical_width * 0.5f * scale, (card_y + 40.0f) * scale,
                           snake_game_over ? 19.0f * scale : 16.0f * scale,
                           (card_width - 24.0f) * scale, on_primary_container);
        char result[72];
        if (snake_game_over) (void)snprintf(result, sizeof(result), "Счёт: %d · коснись для рестарта", snake_score);
        else (void)snprintf(result, sizeof(result), "Счёт: 0 · нажми стрелку или свайпни поле");
        draw_centered_text(result, logical_width * 0.5f * scale, (card_y + 72.0f) * scale,
                           11.0f * scale, (card_width - 24.0f) * scale, on_primary_container);
    }
}

static unsigned count_lines(const char *text) {
    if (text == NULL || *text == 0) return 0;
    unsigned lines = 1;
    for (const char *p = text; *p; ++p) if (*p == '\n') ++lines;
    return lines;
}

static unsigned wrapped_line_count(const char *text, float size, float max_width) {
    if (text == NULL || *text == 0 || max_width <= 0.0f) return 1;
    const unsigned char *cursor = (const unsigned char *)text;
    unsigned lines = 1;
    float line_width = 0.0f;
    while (*cursor != 0) {
        const unsigned cp = utf8_next(&cursor);
        if (cp == '\n') { ++lines; line_width = 0.0f; continue; }
        const float advance = glyph_advance_for_codepoint(cp, size);
        if (line_width > 0.0f && line_width + advance > max_width) { ++lines; line_width = 0.0f; }
        line_width += advance;
    }
    return lines;
}

static void draw_brand_bar(float scale, float width) {
    const float bar_height = 64.0f * scale;
    rectangle(0.0f, 0.0f, width, bar_height, 0xfff3edf7);
    rounded_rectangle(18.0f * scale, 8.0f * scale, 48.0f * scale, 48.0f * scale,
                      24.0f * scale, 0xff6750a4);
    draw_centered_text("C+", 42.0f * scale, 39.0f * scale, 20.0f * scale, 42.0f * scale, 0xffffffff);
    text_line("CpH26NY", 78.0f * scale, 13.0f * scale, 18.0f * scale, 220.0f * scale, 0xff1d1b20);
    text_line("C+ PROJECT  ·  MATERIAL 3", 78.0f * scale, 39.0f * scale, 10.0f * scale, 260.0f * scale, 0xff6750a4);
    text_line("2026", width - 62.0f * scale, 24.0f * scale, 12.0f * scale, 48.0f * scale, 0xff625b71);
    rounded_rectangle(width - 150.0f * scale, 12.0f * scale, 32.0f * scale, 32.0f * scale,
                      16.0f * scale, 0xffece6f0);
    draw_centered_text(dark_theme ? "◑" : "◐", (width - 134.0f) * scale, 33.0f * scale,
                       15.0f * scale, 26.0f * scale, 0xff6750a4);
    rounded_rectangle(width - 106.0f * scale, 12.0f * scale, 32.0f * scale, 32.0f * scale,
                      16.0f * scale, 0xffe8def8);
    draw_centered_text("···", (width - 90.0f) * scale, 33.0f * scale, 13.0f * scale,
                       26.0f * scale, 0xff49454f);
}

static void draw_bottom_navigation(float scale, float width, float height) {
    const float nav_height = 64.0f * scale;
    const float top = height - nav_height;
    const float item_width = width / 3.0f;
    rectangle(0.0f, top, width, nav_height, 0xfff3edf7);
    for (int item = 0; item < 3; ++item) {
        const float center = item_width * ((float)item + 0.5f);
        const uint32_t ink = item == ui_tab ? 0xff1d1b20 : 0xff49454f;
        if (item == ui_tab)
            rounded_rectangle(center - 42.0f * scale, top + 5.0f * scale, 84.0f * scale, 30.0f * scale,
                              15.0f * scale, 0xffe8def8);
        const char *icon = item == 0 ? "C+" : (item == 1 ? "···" : "i");
        const char *label = item == 0 ? "Каталог" : (item == 1 ? "Журнал" : "О проекте");
        draw_centered_text(icon, center, top + 25.0f * scale, 13.0f * scale, 44.0f * scale, ink);
        draw_centered_text(label, center, top + 50.0f * scale, 10.0f * scale, item_width - 4.0f * scale, ink);
    }
}

static void draw_fab(float scale, float width, float height) {
    const float nav_top = height - 64.0f * scale;
    const float size = 54.0f * scale;
    const float x = width - 20.0f * scale - size;
    const float y = nav_top - 66.0f * scale;
    rounded_rectangle(x, y, size, size, 18.0f * scale, 0xffeaddff);
    draw_centered_text("▶", x + size * 0.5f, y + 35.0f * scale, 17.0f * scale, size, 0xff21005d);
}

static void draw_filter_chips(float x, float y, float scale, float max_width) {
    static const char *labels[] = {"Все", "Игры", "Медиа"};
    static const float widths[] = {52.0f, 64.0f, 74.0f};
    float cursor = x;
    for (int i = 0; i < 3; ++i) {
        const float chip_width = widths[i] * scale;
        if (cursor + chip_width > x + max_width) break;
        const uint32_t fill = i == ui_filter ? 0xffe8def8u : 0xfffef7ffu;
        rounded_rectangle(cursor, y, chip_width, 30.0f * scale, 15.0f * scale, 0xff79747eu);
        rounded_rectangle(cursor + scale, y + scale, chip_width - 2.0f * scale, 28.0f * scale,
                          14.0f * scale, fill);
        draw_centered_text(labels[i], cursor + chip_width * 0.5f, y + 20.0f * scale,
                           11.0f * scale, chip_width - 8.0f * scale,
                           i == ui_filter ? 0xff1d192bu : 0xff49454fu);
        cursor += (chip_width + 8.0f * scale);
    }
}

static int project_matches_filter(const char *title, const char *path) {
    if (ui_filter == 0 || path == NULL) return 1;
    const int is_media = strstr(path, "media") != NULL || strstr(path, "image") != NULL ||
                         strstr(title, "Медиа") != NULL || strstr(title, "Изображ") != NULL;
    return ui_filter == 2 ? is_media : !is_media;
}

static void draw_project_rows(const char *titles, float x, float y, float width, float scale, unsigned limit, float row_step, float row_height) {
    char *copy = copy_text(titles);
    visible_item_count = 0;
    if (copy == NULL) return;
    unsigned source_index = 0;
    unsigned shown = 0;
    for (char *line = strtok(copy, "\n"); line != NULL && shown < limit; line = strtok(NULL, "\n"), ++source_index) {
        char *description = strchr(line, '\t');
        if (description != NULL) *description++ = '\0';
        if (!project_matches_filter(line, description)) continue;
        const float row_y = y + (float)shown * row_step;
        rounded_rectangle(x, row_y, width, row_height, 16.0f * scale, 0xffece6f0);
        rounded_rectangle(x + 10.0f * scale, row_y + (row_height - 40.0f * scale) * 0.5f,
                          40.0f * scale, 40.0f * scale, 14.0f * scale, 0xffeaddff);
        draw_centered_text(description != NULL ? "C+" : ">", x + 30.0f * scale,
                           row_y + row_height * 0.5f + 5.0f * scale, 17.0f * scale,
                           36.0f * scale, 0xff6750a4);
        text_line(line, x + 62.0f * scale, row_y + (description != NULL ? 10.0f : 18.0f) * scale,
                  15.0f * scale, width - 106.0f * scale, 0xff1d1b20);
        if (description != NULL)
            text_line(description, x + 62.0f * scale, row_y + 35.0f * scale, 10.0f * scale,
                      width - 108.0f * scale, 0xff625b71);
        text_line(">", x + width - 28.0f * scale, row_y + (row_height - 22.0f * scale) * 0.5f,
                  20.0f * scale, 20.0f * scale, 0xff6750a4);
        if (shown < 12) visible_entry_indices[shown] = source_index;
        ++shown;
    }
    visible_item_count = shown;
    free(copy);
}

static float draw_output_card(const char *output, float x, float y, float width, float scale, float max_height) {
    const float inset = 16.0f * scale;
    const float text_size = 14.0f * scale;
    const float text_width = width - inset * 2.0f;
    const unsigned lines = wrapped_line_count(output, text_size, text_width);
    float height = 2.0f * inset + (float)lines * text_size * 1.42f;
    if (height < 76.0f * scale) height = 76.0f * scale;
    if (height > max_height) height = max_height;
    rounded_rectangle(x, y, width, height, 18.0f * scale, 0xffece6f0);
    if (output != NULL && *output != 0)
        text_line(output, x + inset, y + inset, text_size, text_width, 0xff1d1b20);
    return height;
}

static void demo_snack(const char *message, unsigned action) {
    (void)snprintf(demo_snack_text, sizeof(demo_snack_text), "%s", message != NULL ? message : "");
    demo_snack_visible = 1;
    demo_snack_action = action;
    demo_snack_deadline_ms = monotonic_milliseconds() + 5000u;
}

static void draw_demo_switch(float x, float y, float scale, int enabled) {
    rounded_rectangle(x, y, 52.0f * scale, 32.0f * scale, 16.0f * scale,
                      enabled ? 0xff6750a4 : 0xffe6e0e9);
    rounded_rectangle(x + (enabled ? 24.0f : 4.0f) * scale, y + 4.0f * scale,
                      24.0f * scale, 24.0f * scale, 12.0f * scale,
                      enabled ? 0xffeaddff : 0xff79747e);
}

static void draw_demo_nav(float scale, float width, float height) {
    const float nav_height = 64.0f * scale;
    const float top = height - nav_height;
    rectangle(0, top, width, nav_height, 0xfff3edf7);
    for (int i = 0; i < 3; ++i) {
        const float cx = width * ((float)i + 0.5f) / 3.0f;
        const uint32_t ink = selected_nav == i ? 0xff1d1b20 : 0xff49454f;
        if (selected_nav == i) rounded_rectangle(cx - 32.0f * scale, top + 4.0f * scale,
                                            64.0f * scale, 30.0f * scale, 15.0f * scale, 0xffe8def8);
        draw_centered_text(i == 0 ? "H" : (i == 1 ? "S" : "P"), cx, top + 26.0f * scale,
                           16.0f * scale, 38.0f * scale, ink);
        draw_centered_text(i == 0 ? "Главная" : (i == 1 ? "Поиск" : "Профиль"), cx,
                           top + 51.0f * scale, 10.0f * scale, width / 3.0f - 6.0f * scale, ink);
    }
}

static void render_demo_home(float scale) {
    if (demo_snack_visible && monotonic_milliseconds() >= demo_snack_deadline_ms) demo_snack_visible = 0;
    demo_progress = 40 + (int)((monotonic_milliseconds() / 1500u) % 61u);
    const float width = (float)screen_width;
    const float height = (float)screen_height;
    const float nav_top = height - 64.0f * scale;
    const float header_h = 64.0f * scale;
    const float panel_w = fminf(width - 32.0f * scale, 600.0f * scale);
    const float x = (width - panel_w) * 0.5f;
    const float inset = 16.0f * scale;
    const float max_w = panel_w - inset * 2.0f;

    rectangle(0, 0, width, height, 0xfffef7ff);
    rectangle(0, 0, width, header_h, 0xfff3edf7);
    rounded_rectangle(22.0f * scale, 22.0f * scale, 20.0f * scale, 2.0f * scale, scale, 0xff49454f);
    rounded_rectangle(22.0f * scale, 30.0f * scale, 20.0f * scale, 2.0f * scale, scale, 0xff49454f);
    rounded_rectangle(22.0f * scale, 38.0f * scale, 20.0f * scale, 2.0f * scale, scale, 0xff49454f);
    text_line("My App", 64.0f * scale, 17.0f * scale, 22.0f * scale, width - 190.0f * scale, 0xff1d1b20);
    draw_centered_text("◐", width - 104.0f * scale, 40.0f * scale, 21.0f * scale, 44.0f * scale, 0xff49454f);
    rounded_rectangle(width - 50.0f * scale, 21.0f * scale, 4.0f * scale, 4.0f * scale, 2.0f * scale, 0xff49454f);
    rounded_rectangle(width - 50.0f * scale, 30.0f * scale, 4.0f * scale, 4.0f * scale, 2.0f * scale, 0xff49454f);
    rounded_rectangle(width - 50.0f * scale, 39.0f * scale, 4.0f * scale, 4.0f * scale, 2.0f * scale, 0xff49454f);

    const float clip_top = 72.0f * scale;
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, (GLint)(height - nav_top), screen_width, (GLsizei)(nav_top - clip_top));
    const float scroll = demo_scroll_y * scale;
    float y = 80.0f * scale - scroll;

    rounded_rectangle(x, y, panel_w, 110.0f * scale, 16.0f * scale, 0xffeaddff);
    text_line("Материальный дизайн", x + 20.0f * scale, y + 24.0f * scale, 24.0f * scale, max_w - 8.0f * scale, 0xff21005d);
    text_line("Material You · Adaptive · Modern", x + 20.0f * scale, y + 61.0f * scale, 14.0f * scale, max_w - 8.0f * scale, 0xff49454f);
    y += 122.0f * scale;

    if (demo_banner_visible) {
        rounded_rectangle(x, y, panel_w, 72.0f * scale, 12.0f * scale, 0xffe8def8);
        draw_centered_text("i", x + 28.0f * scale, y + 42.0f * scale, 20.0f * scale, 28.0f * scale, 0xff6750a4);
        text_line("Это демонстрация интерфейса в стиле Android Material Design 3.",
                  x + 52.0f * scale, y + 17.0f * scale, 13.0f * scale, panel_w - 132.0f * scale, 0xff1d192b);
        rounded_rectangle(x + panel_w - 74.0f * scale, y + 18.0f * scale,
                          60.0f * scale, 36.0f * scale, 18.0f * scale, 0xffeaddff);
        draw_centered_text("OK", x + panel_w - 44.0f * scale, y + 41.0f * scale, 12.0f * scale,
                           50.0f * scale, 0xff6750a4);
        y += 84.0f * scale;
    }

    rounded_rectangle(x, y, panel_w, 58.0f * scale, 5.0f * scale, 0xff79747e);
    rounded_rectangle(x + scale, y + scale, panel_w - 2.0f * scale, 56.0f * scale, 4.0f * scale, 0xfffef7ff);
    text_line(demo_input_text[0] != '\0' ? demo_input_text : "Введите сообщение", x + 14.0f * scale, y + 22.0f * scale, 12.0f * scale, max_w, demo_input_text[0] != '\0' ? 0xff1d1b20 : 0xff625b71);
    y += 72.0f * scale;

    text_line("Категория", x, y + 16.0f * scale, 14.0f * scale, max_w, 0xff6750a4);
    y += 28.0f * scale;
    const char *chips[] = {"Java", "Kotlin", "Compose", "Flutter"};
    const float chip_width[] = {78, 86, 96, 86};
    float cx = x;
    float chip_row_offset = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const float cw = chip_width[i] * scale;
        if (cx + cw > x + panel_w - inset && cx > x) { cx = x; chip_row_offset += 44.0f * scale; }
        rounded_rectangle(cx, y + chip_row_offset, cw, 36.0f * scale, 18.0f * scale,
                          i == demo_category ? 0xffe8def8 : 0xfffef7ff);
        text_line(chips[i], cx + 14.0f * scale, y + chip_row_offset + 11.0f * scale, 13.0f * scale,
                  cw - 20.0f * scale, i == demo_category ? 0xff1d192b : 0xff49454f);
        cx += cw + 8.0f * scale;
    }
    y += 52.0f * scale + chip_row_offset;

    text_line("Кнопки", x, y + 14.0f * scale, 14.0f * scale, max_w, 0xff6750a4);
    y += 26.0f * scale;
    rounded_rectangle(x, y, 102.0f * scale, 40.0f * scale, 20.0f * scale, 0xff6750a4);
    draw_centered_text("Filled", x + 51.0f * scale, y + 25.0f * scale, 14.0f * scale, 90.0f * scale, 0xffffffff);
    rounded_rectangle(x + 110.0f * scale, y, 102.0f * scale, 40.0f * scale, 20.0f * scale, 0xffe8def8);
    draw_centered_text("Tonal", x + 161.0f * scale, y + 25.0f * scale, 14.0f * scale, 90.0f * scale, 0xff1d192b);
    rounded_rectangle(x + 220.0f * scale, y, 122.0f * scale, 40.0f * scale, 20.0f * scale, 0xff79747e);
    rounded_rectangle(x + 221.0f * scale, y + scale, 120.0f * scale, 38.0f * scale, 19.0f * scale, 0xfffef7ff);
    draw_centered_text("Outlined", x + 281.0f * scale, y + 25.0f * scale, 14.0f * scale, 110.0f * scale, 0xff6750a4);
    y += 52.0f * scale;

    rounded_rectangle(x, y, panel_w, 176.0f * scale, 12.0f * scale, 0xffece6f0);
    const char *switch_labels[] = {"Тёмная тема", "Уведомления", "Автосохранение"};
    const int switch_values[] = {dark_theme, demo_notifications, demo_autosave};
    for (int i = 0; i < 3; ++i) {
        const float sy = y + (13.0f + (float)i * 54.0f) * scale;
        text_line(switch_labels[i], x + 16.0f * scale, sy + 8.0f * scale, 14.0f * scale, panel_w - 100.0f * scale, 0xff1d1b20);
        draw_demo_switch(x + panel_w - 72.0f * scale, sy, scale, switch_values[i]);
    }
    y += 190.0f * scale;

    rounded_rectangle(x, y, panel_w, 76.0f * scale, 12.0f * scale, 0xffece6f0);
    text_line("Загрузка", x + 16.0f * scale, y + 13.0f * scale, 14.0f * scale, 220.0f * scale, 0xff49454f);
    char percent[16]; (void)snprintf(percent, sizeof(percent), "%d%%", demo_progress);
    text_line(percent, x + panel_w - 54.0f * scale, y + 13.0f * scale, 14.0f * scale, 42.0f * scale, 0xff1d1b20);
    rounded_rectangle(x + 16.0f * scale, y + 40.0f * scale, panel_w - 32.0f * scale, 8.0f * scale, 4.0f * scale, 0xffe6e0e9);
    rounded_rectangle(x + 16.0f * scale, y + 40.0f * scale, (panel_w - 32.0f * scale) * ((float)demo_progress / 100.0f),
                      8.0f * scale, 4.0f * scale, 0xff6750a4);
    y += 92.0f * scale;

    text_line("Недавние", x, y + 16.0f * scale, 14.0f * scale, max_w, 0xff6750a4);
    y += 28.0f * scale;
    rounded_rectangle(x, y, panel_w, (180.0f + demo_contact_count * 58.0f) * scale, 12.0f * scale, 0xffece6f0);
    const char *names[] = {"Анна Смирнова", "Максим Петров", "Команда разработки"};
    const char *subtitles[] = {"Привет! Как дела?", "Созвон в 15:00", "Новый релиз готов"};
    for (int i = 0; i < 3 + demo_contact_count; ++i) {
        const float iy = y + (float)i * 58.0f * scale;
        const char *name = i < 3 ? names[i] : "Добавлено только что";
        const char *sub = i == 0 ? subtitles[0] : (i == 1 ? subtitles[1] : (i == 2 ? subtitles[2] : "Добавлено только что"));
        rounded_rectangle(x + 12.0f * scale, iy + 9.0f * scale, 40.0f * scale, 40.0f * scale,
                          20.0f * scale, i == 0 ? 0xffeaddff : 0xff6750a4);
        draw_centered_text(i == 0 ? "A" : (i == 1 ? "М" : (i == 2 ? "К" : "+")),
                           x + 32.0f * scale, iy + 36.0f * scale, 18.0f * scale, 34.0f * scale, 0xffffffff);
        text_line(name, x + 64.0f * scale, iy + 12.0f * scale, 15.0f * scale, panel_w - 82.0f * scale, 0xff1d1b20);
        text_line(sub, x + 64.0f * scale, iy + 34.0f * scale, 13.0f * scale, panel_w - 82.0f * scale, 0xff49454f);
    }
    y += (194.0f + demo_contact_count * 58.0f) * scale;
    text_line("Журнал", x, y + 16.0f * scale, 14.0f * scale, max_w, 0xff6750a4);
    y += 30.0f * scale;
    rounded_rectangle(x, y, panel_w, 108.0f * scale, 5.0f * scale, 0xff79747e);
    rounded_rectangle(x + scale, y + scale, panel_w - 2.0f * scale, 106.0f * scale, 4.0f * scale, 0xfffef7ff);
    text_line("Приложение запущено (Material You)", x + 14.0f * scale, y + 20.0f * scale,
              12.0f * scale, max_w - 24.0f * scale, 0xff49454f);
    text_line("Android UI · Native OpenGL ES", x + 14.0f * scale, y + 44.0f * scale,
              12.0f * scale, max_w - 24.0f * scale, 0xff49454f);
    glDisable(GL_SCISSOR_TEST);

    draw_demo_nav(scale, width, height);
    const float fab_x = x + panel_w - 64.0f * scale;
    const float fab_y = nav_top - 80.0f * scale;
    rounded_rectangle(fab_x, fab_y, 56.0f * scale, 56.0f * scale, 18.0f * scale, 0xffeaddff);
    draw_centered_text("+", fab_x + 28.0f * scale, fab_y + 38.0f * scale, 25.0f * scale, 48.0f * scale, 0xff21005d);
    if (demo_snack_visible) {
        const float snack_w = fminf(panel_w - 16.0f * scale, 520.0f * scale);
        const float snack_x = (width - snack_w) * 0.5f;
        const float snack_y = nav_top - 74.0f * scale;
        rounded_rectangle(snack_x, snack_y, snack_w, 56.0f * scale, 8.0f * scale, 0xff322f35);
        text_line(demo_snack_text, snack_x + 16.0f * scale, snack_y + 22.0f * scale, 13.0f * scale,
                  snack_w - 120.0f * scale, 0xfff4eff7);
        if (demo_snack_action != 0) draw_centered_text("ОТМЕНА", snack_x + snack_w - 56.0f * scale,
                     snack_y + 34.0f * scale, 12.0f * scale, 100.0f * scale, 0xffd0bcff);
    }
    if (demo_dialog_visible) {
        rectangle(0, 0, width, height, 0x66000000);
        const float dw = fminf(360.0f * scale, width - 32.0f * scale);
        const float dh = 208.0f * scale;
        const float dx = (width - dw) * 0.5f, dy = (height - dh) * 0.5f;
        rounded_rectangle(dx, dy, dw, dh, 28.0f * scale, 0xfff3edf7);
        text_line("Подтверждение", dx + 24.0f * scale, dy + 38.0f * scale, 22.0f * scale, dw - 48.0f * scale, 0xff1d1b20);
        text_line("Вы уверены, что хотите выполнить действие?", dx + 24.0f * scale, dy + 80.0f * scale,
                  14.0f * scale, dw - 48.0f * scale, 0xff49454f);
        draw_centered_text("ОТМЕНА", dx + dw - 150.0f * scale, dy + dh - 25.0f * scale, 12.0f * scale, 90.0f * scale, 0xff6750a4);
        rounded_rectangle(dx + dw - 126.0f * scale, dy + dh - 48.0f * scale, 106.0f * scale, 36.0f * scale,
                          18.0f * scale, 0xff6750a4);
        draw_centered_text("ПРОДОЛЖИТЬ", dx + dw - 73.0f * scale, dy + dh - 24.0f * scale,
                           11.0f * scale, 100.0f * scale, 0xffffffff);
    }
}

static void render_landscape(const char *titles, const char *output, float scale) {
    const float width = (float)screen_width;
    const float height = (float)screen_height;
    const float logical_height = height / scale;
    const float pad = 22.0f * scale;
    const float nav_top = height - 64.0f * scale;
    const float left_width = width * 0.47f;
    const float right_x = width * 0.51f;
    const float right_width = width - right_x - pad;
    draw_brand_bar(scale, width);

    const char *left_title = ui_tab == 0 ? (ui_controls_mode ? "Действия" : "Каталог проектов") :
                             (ui_tab == 1 ? "Журнал" : "О проекте");
    const char *left_subtitle = ui_tab == 0 ? (ui_controls_mode ? "Нажми действие программы" : "Все проекты из main.cp") :
                                (ui_tab == 1 ? "Последний вывод C+ runtime" : "Встроенный C+ Playground");
    text_line(left_title, pad, 80.0f * scale, 22.0f * scale, left_width - pad * 2.0f, 0xff1d1b20);
    text_line(left_subtitle, pad, 109.0f * scale, 12.0f * scale, left_width - pad * 2.0f, 0xff49454f);

    if (ui_tab == 0 && !ui_controls_mode) draw_filter_chips(pad, 126.0f * scale, scale, left_width - pad * 2.0f);
    const float logical_row_y = ui_controls_mode ? 142.0f : 164.0f;
    const float row_y = logical_row_y * scale;
    const float row_step = 68.0f * scale;
    const float row_height = 60.0f * scale;
    unsigned limit = 0;
    if (ui_tab == 0) {
        const float room = (nav_top / scale - 10.0f - logical_row_y) / 68.0f;
        limit = room > 0.0f ? (unsigned)room : 0;
        if (limit > 12) limit = 12;
        const unsigned total = count_lines(titles);
        if (limit > total) limit = total;
        draw_project_rows(titles, pad, row_y, left_width - pad * 2.0f, scale, limit, row_step, row_height);
    } else {
        visible_item_count = 0;
        rounded_rectangle(pad, row_y, left_width - pad * 2.0f, 82.0f * scale, 18.0f * scale,
                          ui_tab == 1 ? 0xffe8def8 : 0xffeaddff);
        text_line(ui_tab == 1 ? "Журнал C+" : "CpH26NY", pad + 16.0f * scale, row_y + 16.0f * scale,
                  17.0f * scale, left_width - pad * 2.0f - 32.0f * scale, 0xff21005d);
        text_line(ui_tab == 1 ? "Текущий результат программы" : "Нативный Material 3 UI",
                  pad + 16.0f * scale, row_y + 47.0f * scale, 11.0f * scale,
                  left_width - pad * 2.0f - 32.0f * scale, 0xff49454f);
        if (ui_tab == 2) {
            text_line("C+ проекты запускаются через общий runtime.", pad, row_y + 105.0f * scale,
                      12.0f * scale, left_width - pad * 2.0f, 0xff49454f);
            text_line("Каталог управляется файлом main.cp.", pad, row_y + 132.0f * scale,
                      12.0f * scale, left_width - pad * 2.0f, 0xff49454f);
        }
    }

    const char *right_title = ui_tab == 0 ? "ВЫВОД C+" : (ui_tab == 1 ? "ПОСЛЕДНИЙ ВЫВОД" : "О ПРИЛОЖЕНИИ");
    text_line(right_title, right_x, 80.0f * scale, 12.0f * scale, right_width, 0xff625b71);
    const float hero_y = 104.0f * scale;
    const float hero_height = ui_tab == 0 && !ui_controls_mode ? 80.0f * scale : 60.0f * scale;
    rounded_rectangle(right_x, hero_y, right_width, hero_height, 18.0f * scale,
                      ui_tab == 2 ? 0xffeaddff : 0xffe8def8);
    const char *hero_title = ui_tab == 2 ? "C+ Playground" : (ui_controls_mode ? "Программа запущена" : "Привет! Выбирай проект");
    const char *hero_subtitle = ui_tab == 2 ? "Android · C+ · native UI" :
                                (ui_controls_mode ? "Доступны действия из исходного кода" : "Интерфейс Material 3 · работает офлайн");
    text_line(hero_title, right_x + 17.0f * scale, hero_y + 14.0f * scale, 17.0f * scale,
              right_width - 34.0f * scale, 0xff21005d);
    text_line(hero_subtitle, right_x + 17.0f * scale, hero_y + 43.0f * scale, 11.0f * scale,
              right_width - 34.0f * scale, 0xff49454f);

    float output_y = hero_y + hero_height + 20.0f * scale;
    if (ui_tab == 0 || ui_tab == 1) {
        text_line(ui_tab == 0 ? "ВЫВОД ПРОГРАММЫ" : "ЖУРНАЛ ВЫПОЛНЕНИЯ",
                  right_x, output_y, 10.0f * scale, right_width, 0xff625b71);
        output_y += 18.0f * scale;
        const char *visible_output = output != NULL && *output != 0 ? output : "Выбери проект в каталоге, чтобы увидеть вывод.";
        float remaining = nav_top - output_y - 12.0f * scale;
        if (remaining > 0.0f) (void)draw_output_card(visible_output, right_x, output_y, right_width, scale, remaining);
    } else {
        rounded_rectangle(right_x, output_y, right_width, 74.0f * scale, 18.0f * scale, 0xfff3edf7);
        draw_centered_text("NATIVE · C+ RUNTIME", right_x + right_width * 0.5f,
                           output_y + 42.0f * scale, 13.0f * scale, right_width - 24.0f * scale, 0xff6750a4);
    }

    if (ui_tab == 0 && !ui_controls_mode && ui_filter == 0 && visible_item_count > 0) draw_fab(scale, width, height);
    draw_demo_nav(scale, width, height);
    render_images(scale);
    (void)logical_height;
}

static void render_portrait(const char *titles, const char *output, float scale) {
    const float width = (float)screen_width;
    const float height = (float)screen_height;
    const float pad = 18.0f * scale;
    const float nav_top = height - 64.0f * scale;
    draw_brand_bar(scale, width);
    text_line(ui_tab == 0 ? (ui_controls_mode ? "Действия программы" : "Каталог проектов") :
              (ui_tab == 1 ? "Журнал C+" : "О проекте"), pad, 78.0f * scale, 23.0f * scale,
              width - pad * 2.0f, 0xff1d1b20);
    text_line(ui_tab == 0 ? "Проекты из корневого main.cp" :
              (ui_tab == 1 ? "Последний запуск и вывод" : "C+ Playground · Android"),
              pad, 110.0f * scale, 12.0f * scale, width - pad * 2.0f, 0xff49454f);

    float content_y = 136.0f * scale;
    if (ui_tab == 0) {
        rounded_rectangle(pad, content_y, width - 2.0f * pad, 78.0f * scale, 18.0f * scale, 0xffeaddff);
        text_line("C+ Playground", pad + 16.0f * scale, content_y + 14.0f * scale,
                  18.0f * scale, width - 2.0f * pad - 32.0f * scale, 0xff21005d);
        text_line("Material 3 · нативный интерфейс", pad + 16.0f * scale, content_y + 45.0f * scale,
                  11.0f * scale, width - 2.0f * pad - 32.0f * scale, 0xff49454f);
        content_y += 96.0f * scale;
        text_line(ui_controls_mode ? "ДЕЙСТВИЯ" : "ТВОИ ПРОЕКТЫ", pad, content_y, 10.0f * scale,
                  width - 2.0f * pad, 0xff6750a4);
        content_y += 18.0f * scale;
        if (!ui_controls_mode) {
            draw_filter_chips(pad, content_y, scale, width - 2.0f * pad);
            content_y += 38.0f * scale;
        }
        const float row_y = content_y;
        const float row_step = 66.0f * scale;
        const float row_height = 58.0f * scale;
        float room = (nav_top / scale - row_y / scale - 150.0f) / 66.0f;
        unsigned limit = room > 0.0f ? (unsigned)room : 0;
        if (limit > 10) limit = 10;
        const unsigned total = count_lines(titles);
        if (limit > total) limit = total;
        draw_project_rows(titles, pad, row_y, width - 2.0f * pad, scale, limit, row_step, row_height);
        content_y = row_y + (float)limit * row_step + 5.0f * scale;
    } else {
        visible_item_count = 0;
        rounded_rectangle(pad, content_y, width - 2.0f * pad, 82.0f * scale, 18.0f * scale,
                          ui_tab == 1 ? 0xffe8def8 : 0xffeaddff);
        text_line(ui_tab == 1 ? "Журнал выполнения" : "О приложении",
                  pad + 16.0f * scale, content_y + 16.0f * scale, 17.0f * scale,
                  width - 2.0f * pad - 32.0f * scale, 0xff21005d);
        text_line(ui_tab == 1 ? "Последний результат C+" : "C+ · Android · Material 3",
                  pad + 16.0f * scale, content_y + 47.0f * scale, 11.0f * scale,
                  width - 2.0f * pad - 32.0f * scale, 0xff49454f);
        content_y += 98.0f * scale;
    }

    if (ui_tab != 2) {
        text_line(ui_tab == 0 ? "ВЫВОД C+" : "ПОСЛЕДНИЙ ВЫВОД", pad, content_y,
                  10.0f * scale, width - 2.0f * pad, 0xff625b71);
        content_y += 18.0f * scale;
        const char *visible_output = output != NULL && *output != 0 ? output : "Выбери проект, чтобы увидеть результат.";
        const float remaining = nav_top - content_y - 10.0f * scale;
        if (remaining > 0.0f) (void)draw_output_card(visible_output, pad, content_y, width - 2.0f * pad, scale, remaining);
    } else {
        rounded_rectangle(pad, content_y, width - 2.0f * pad, 76.0f * scale, 18.0f * scale, 0xfff3edf7);
        text_line("Проекты загружаются из main.cp.", pad + 16.0f * scale,
                  content_y + 19.0f * scale, 12.0f * scale, width - 2.0f * pad - 32.0f * scale, 0xff49454f);
        text_line("Все экраны нарисованы в C / GLES.", pad + 16.0f * scale,
                  content_y + 44.0f * scale, 11.0f * scale, width - 2.0f * pad - 32.0f * scale, 0xff49454f);
    }
    if (ui_tab == 0 && !ui_controls_mode && ui_filter == 0 && visible_item_count > 0) draw_fab(scale, width, height);
    draw_demo_nav(scale, width, height);
    render_images(scale);
}

void cgui_gl_render(int width, int height) {
    if (width <= 0 || height <= 0 || program == 0) return;
    screen_width = width;
    screen_height = height;
    glViewport(0, 0, width, height);
    glUseProgram(program);

    pthread_mutex_lock(&state_mutex);
    const uint32_t background = themed_color(0xfffef7ffu);
    glClearColor(((background >> 16) & 255u) / 255.0f,
                 ((background >> 8) & 255u) / 255.0f,
                 (background & 255u) / 255.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (snake_mode) {
        const float horizontal_scale = (float)width / 400.0f;
        const float vertical_scale = (float)height / 780.0f;
        const float scale = horizontal_scale < vertical_scale ? horizontal_scale : vertical_scale;
        render_snake((float)width, (float)height, scale > 0.0f ? scale : 1.0f);
        pthread_mutex_unlock(&state_mutex);
        return;
    }
    if (demo_home) {
        const int landscape = width > height * 1.1f;
        const float horizontal_scale = (float)width / (landscape ? 820.0f : 400.0f);
        const float vertical_scale = (float)height / (landscape ? 400.0f : 820.0f);
        const float scale = horizontal_scale < vertical_scale ? horizontal_scale : vertical_scale;
        render_demo_home(scale > 0.0f ? scale : 1.0f);
        pthread_mutex_unlock(&state_mutex);
        return;
    }
    const char *titles = menu_titles != NULL ? menu_titles : "";
    const char *output = program_output != NULL ? program_output : "";
    if (width > height * 1.1f) {
        const float horizontal_scale = (float)width / 820.0f;
        const float vertical_scale = (float)height / 400.0f;
        const float scale = horizontal_scale < vertical_scale ? horizontal_scale : vertical_scale;
        render_landscape(titles, output, scale > 0.0f ? scale : 1.0f);
    } else {
        const float horizontal_scale = (float)width / 400.0f;
        const float vertical_scale = (float)height / 820.0f;
        const float scale = horizontal_scale < vertical_scale ? horizontal_scale : vertical_scale;
        render_portrait(titles, output, scale > 0.0f ? scale : 1.0f);
    }
    pthread_mutex_unlock(&state_mutex);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeRender(JNIEnv *env, jclass type, jint width, jint height) {
    (void)env; (void)type;
    cgui_gl_render(width, height);
}

int cgui_gl_touch(float x, float y, int width, int height) {
    if (width <= 0 || height <= 0) return -1;
    const int landscape = width > height * 1.1f;
    const float horizontal_scale = landscape ? (float)width / 820.0f : (float)width / 400.0f;
    const float vertical_scale = landscape ? (float)height / 400.0f : (float)height / 820.0f;
    const float scale = horizontal_scale < vertical_scale ? horizontal_scale : vertical_scale;
    if (scale <= 0.0f) return -1;
    pthread_mutex_lock(&state_mutex);
    const int tab = ui_tab;
    const int controls = ui_controls_mode;
    const int filter = ui_filter;
    const unsigned count = visible_item_count;
    unsigned entry_indices[12];
    memcpy(entry_indices, visible_entry_indices, sizeof(entry_indices));
    const int is_demo = demo_home;
    pthread_mutex_unlock(&state_mutex);

    const float nav_top = (float)height - 64.0f * scale;
    if (y >= nav_top) {
        int item = (int)(x / ((float)width / 3.0f));
        if (item < 0) item = 0;
        if (item > 2) item = 2;
        return 100 + item;
    }
    if (is_demo) {
        pthread_mutex_lock(&state_mutex);
#define DEMO_TOUCH_RETURN(code) do { pthread_mutex_unlock(&state_mutex); return (code); } while (0)
        const float logical_width = (float)width / scale;
        const float lx = x / scale;
        const float ly = y / scale;
        const float panel_width = fminf(logical_width - 32.0f, 600.0f);
        const float left = (logical_width - panel_width) * 0.5f;
        const float scroll = demo_scroll_y;
        if (ly <= 56.0f && lx < 56.0f) { demo_dialog_visible = 1; DEMO_TOUCH_RETURN(440); }
        if (ly <= 56.0f && lx >= logical_width - 140.0f && lx <= logical_width - 72.0f) DEMO_TOUCH_RETURN(210);
        if (ly <= 56.0f && lx > logical_width - 72.0f) { demo_snack("Дополнительные опции", 0); DEMO_TOUCH_RETURN(441); }
        if (demo_dialog_visible) {
            const float dialog_w = fminf(360.0f, logical_width - 32.0f);
            const float dialog_x = (logical_width - dialog_w) * 0.5f;
            const float dialog_y = ((float)height / scale - 208.0f) * 0.5f;
            const int confirmed = lx >= dialog_x + dialog_w - 130.0f && ly >= dialog_y + 148.0f && ly <= dialog_y + 208.0f;
            demo_dialog_visible = 0;
            demo_snack(confirmed ? "Действие выполнено" : "Отменено пользователем", 0);
            DEMO_TOUCH_RETURN(442);
        }
        if (demo_snack_visible && ly * scale >= nav_top - 74.0f * scale && ly * scale < nav_top) {
            if (demo_snack_action && lx > logical_width * 0.58f) {
                if (demo_snack_action == 1) demo_category = demo_previous_category;
                else if (demo_snack_action == 2 && demo_contact_count > 0) --demo_contact_count;
                else if (demo_snack_action == 3) demo_banner_visible = 1;
                else if (demo_snack_action == 5) (void)snprintf(demo_input_text, sizeof(demo_input_text), "%s", demo_previous_input);
                demo_snack("Действие отменено", 0);
            } else demo_snack_visible = 0;
            DEMO_TOUCH_RETURN(443);
        }
        float content_y = 80.0f + 122.0f;
        if (demo_banner_visible) {
            if (ly + scroll >= content_y && ly + scroll <= content_y + 72.0f && lx > left + panel_width - 100.0f) {
                demo_banner_visible = 0; demo_snack("Баннер скрыт", 3); DEMO_TOUCH_RETURN(444);
            }
            content_y += 84.0f;
        }
        const float field_top = content_y;
        if (ly + scroll >= field_top && ly + scroll <= field_top + 58.0f && lx >= left && lx <= left + panel_width) DEMO_TOUCH_RETURN(454);
        content_y += 72.0f; // text field
        const float chip_top = content_y + 28.0f;
        const float chip_widths[] = {78.0f, 86.0f, 96.0f, 86.0f};
        const char *category_names[] = {"Java", "Kotlin", "Compose", "Flutter"};
        float chip_x = left, chip_row_offset = 0.0f;
        for (int i = 0; i < 4; ++i) {
            if (chip_x + chip_widths[i] > left + panel_width - 16.0f && chip_x > left) { chip_x = left; chip_row_offset += 44.0f; }
            if (lx >= chip_x && lx <= chip_x + chip_widths[i] && ly + scroll >= chip_top + chip_row_offset && ly + scroll <= chip_top + chip_row_offset + 36.0f) {
                demo_previous_category = demo_category; demo_category = i;
                char msg[100]; (void)snprintf(msg, sizeof(msg), "Выбрано: %s", category_names[i]);
                demo_snack(msg, 1); DEMO_TOUCH_RETURN(445);
            }
            chip_x += chip_widths[i] + 8.0f;
        }
        const float buttons_top = chip_top + 36.0f + chip_row_offset + 52.0f + 26.0f;
        if (ly + scroll >= buttons_top && ly + scroll <= buttons_top + 42.0f) {
            if (lx >= left && lx <= left + 102.0f) { demo_snack("Filled button нажата", 4); DEMO_TOUCH_RETURN(446); }
            if (lx >= left + 110.0f && lx <= left + 212.0f) {
                if (demo_input_text[0] == '\0') demo_snack("Сначала введите сообщение", 0);
                else { char sent[160]; (void)snprintf(sent, sizeof(sent), "Отправлено: %.130s", demo_input_text); (void)snprintf(demo_previous_input, sizeof(demo_previous_input), "%s", demo_input_text); demo_snack(sent, 5); demo_input_text[0] = '\0'; }
                DEMO_TOUCH_RETURN(447);
            }
            if (lx >= left + 220.0f && lx <= left + 342.0f) { demo_dialog_visible = 1; DEMO_TOUCH_RETURN(448); }
        }
        const float switch_top = buttons_top + 52.0f;
        if (ly + scroll >= switch_top && ly + scroll <= switch_top + 176.0f) {
            const int row = (int)((ly + scroll - switch_top - 13.0f) / 54.0f);
            if (row == 0) { dark_theme = !dark_theme; DEMO_TOUCH_RETURN(449); }
            if (row == 1) { demo_notifications = !demo_notifications; demo_snack(demo_notifications ? "Уведомления включены" : "Уведомления выключены", 0); DEMO_TOUCH_RETURN(450); }
            if (row == 2) { demo_autosave = !demo_autosave; demo_snack(demo_autosave ? "Автосохранение включено" : "Автосохранение выключено", 0); DEMO_TOUCH_RETURN(451); }
        }
        const float recent_top = buttons_top + 52.0f + 190.0f + 92.0f + 28.0f;
        if (ly + scroll >= recent_top && lx > left + panel_width - 90.0f && ly * scale < nav_top) {
            ++demo_contact_count; demo_snack("Добавлен контакт", 2); DEMO_TOUCH_RETURN(452);
        }
        if (ly >= nav_top / scale - 80.0f && lx >= left + panel_width - 80.0f) {
            ++demo_contact_count; demo_snack("Добавлен новый элемент", 2); DEMO_TOUCH_RETURN(452);
        }
        DEMO_TOUCH_RETURN(453);
#undef DEMO_TOUCH_RETURN
    }
    if (y <= 48.0f * scale && x >= (float)width - 154.0f * scale &&
        x <= (float)width - 116.0f * scale) return 210;
    if (y <= 48.0f * scale && x >= (float)width - 110.0f * scale &&
        x <= (float)width - 60.0f * scale) return 102;
    if (tab == 0 && !controls && filter == 0 && count > 0 && x >= (float)width - 82.0f * scale &&
        y >= nav_top - 66.0f * scale) return 200;
    if (tab != 0 || x > (landscape ? (float)width * 0.49f : (float)width)) return -1;

    if (!controls) {
        const float chip_y = (landscape ? 126.0f : 250.0f) * scale;
        const float chip_x = (landscape ? 22.0f : 18.0f) * scale;
        const float chip_widths[] = {52.0f, 64.0f, 74.0f};
        if (y >= chip_y && y <= chip_y + 30.0f * scale) {
            float cursor = chip_x;
            for (int item = 0; item < 3; ++item) {
                const float next = cursor + chip_widths[item] * scale;
                if (x >= cursor && x <= next) return 300 + item;
                cursor = next + 8.0f * scale;
            }
        }
    }

    const float row_top = landscape ? (controls ? 142.0f : 164.0f) * scale
                                    : (controls ? 250.0f : 288.0f) * scale;
    const float row_step = (landscape ? 68.0f : 66.0f) * scale;
    const float row_height = (landscape ? 60.0f : 58.0f) * scale;
    if (y < row_top || row_step <= 0.0f) return -1;
    const unsigned index = (unsigned)((y - row_top) / row_step);
    if (index >= count || index >= 12 || ((y - row_top) - (float)index * row_step) > row_height) return -1;
    return (int)entry_indices[index];
}

JNIEXPORT jint JNICALL
Java_dev_cplus_playground_GlBridge_nativeTouch(JNIEnv *env, jclass type, jfloat x, jfloat y, jint width, jint height) {
    (void)env; (void)type;
    return (jint)cgui_gl_touch(x, y, width, height);
}
