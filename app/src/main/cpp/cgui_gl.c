#include <jni.h>
#include <GLES3/gl3.h>
#include <math.h>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <android/configuration.h>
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
#include "cgui.h"
#include "roboto_font_data.h"

#define ATLAS_COLUMNS 32
#define ATLAS_CELL_W 32
#define ATLAS_CELL_H 40
#define ATLAS_WIDTH (ATLAS_COLUMNS * ATLAS_CELL_W)
#define ATLAS_HEIGHT 960
#define TEXT_VERTEX_FLOATS (6 * 5)
#define NATIVE_TEXT_SCALE 1.0f

static GLuint program;
static GLuint font_texture;
static uint8_t *font_alpha;
static unsigned char *loaded_font_data;
static stbtt_fontinfo loaded_font;
static float loaded_font_scale;
static float glyph_advances[703];
static uint8_t glyph_bitmap_x[703], glyph_bitmap_y[703];
static uint8_t glyph_bitmap_width[703], glyph_bitmap_height[703];
static int16_t glyph_x_offsets[703], glyph_y_offsets[703];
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
static GLint icon_mode_uniform;
static GLint icon_type_uniform;
static int screen_width;
static int screen_height;
static float display_density = 1.0f;
static int system_safe_top_px;
static int system_safe_bottom_px;
static char *menu_titles;
static char *program_output;
static unsigned visible_item_count;
static int ui_controls_mode;
static int ui_tab;
static int ui_filter;
static int dark_theme = 0;
static unsigned visible_entry_indices[12];
static float ui_scroll_y;
static pthread_mutex_t state_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Edit these two values to tune the built-in Snake game. Grid cells stay square. */
#define SNAKE_GRID_SIZE 18
#define SNAKE_BUTTON_ROUNDNESS_PERCENT 50
#define SNAKE_MAX_GRID 24
#define SNAKE_MAX_CELLS (SNAKE_MAX_GRID * SNAKE_MAX_GRID)
#if SNAKE_GRID_SIZE < 8 || SNAKE_GRID_SIZE > SNAKE_MAX_GRID
#error "SNAKE_GRID_SIZE must be between 8 and 24"
#endif
#if SNAKE_BUTTON_ROUNDNESS_PERCENT < 0 || SNAKE_BUTTON_ROUNDNESS_PERCENT > 100
#error "SNAKE_BUTTON_ROUNDNESS_PERCENT must be between 0 and 100"
#endif
#define SNAKE_UP 0
#define SNAKE_RIGHT 1
#define SNAKE_DOWN 2
#define SNAKE_LEFT 3
enum { CGUI_ICON_SUN = 0, CGUI_ICON_MOON = 1, CGUI_ICON_CHEVRON_RIGHT = 2, CGUI_ICON_CHEVRON_LEFT = 3, CGUI_ICON_CHEVRON_UP = 4, CGUI_ICON_CHEVRON_DOWN = 5 };
static void draw_sdf_icon(float center_x, float center_y, float size, int icon_type, uint32_t color);
static void rounded_rectangle(float x, float y, float width, float height, float radius, uint32_t color);
static void text_line(const char *text, float x, float y, float size, float max_width, uint32_t color);
typedef struct { int x; int y; } SnakeCell;
typedef struct { float left; float top; float right; float bottom; } UiRect;
static int snake_mode;
static int scene3d_enabled, scene3d_width, scene3d_height, scene3d_depth;
static int fps_camera_enabled, fps_camera_x, fps_camera_y, fps_camera_z, fps_camera_yaw;
static float fps_camera_smooth_x, fps_camera_smooth_y, fps_camera_smooth_z, fps_camera_smooth_yaw;
static int fps_camera_smooth_initialized;
typedef struct { int x, y, z, width, height, depth; uint32_t color; } CguiBox3D;
static CguiBox3D scene3d_boxes[1024];
static int scene3d_box_count;
static SnakeCell snake_body[SNAKE_MAX_CELLS];
static SnakeCell snake_previous_body[SNAKE_MAX_CELLS];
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
static UiRect snake_dpad_bounds[4];
static int snake_pressed_direction = -1;
static int snake_released_direction = -1;
static const int snake_grid_size = SNAKE_GRID_SIZE;
static const int snake_button_roundness = SNAKE_BUTTON_ROUNDNESS_PERCENT;
static uint64_t snake_last_tick_ms;
static uint64_t snake_move_started_ms;
static uint64_t snake_food_spawn_ms;
static uint64_t snake_head_pulse_ms;
static uint64_t snake_game_over_started_ms;
static uint64_t snake_button_press_started_ms;
static uint64_t snake_button_release_started_ms;
static int new_year_enabled;
static int new_year_tree_x, new_year_tree_y, new_year_tree_width, new_year_tree_height;
static int new_year_tree_tiers, new_year_branch_snow, new_year_star;
static int new_year_light_count, new_year_blink_lights, new_year_snow_count, new_year_snow_speed;
static int new_year_draw_tree, new_year_draw_snow;
static uint64_t new_year_start_ms;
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
    "uniform float uTextMode; uniform float uImageMode; uniform float uIconMode; uniform float uIconType;"
    "in vec2 vUV; in float vCoverage; out vec4 fragColor;"
    "float sdSegment(vec2 p, vec2 a, vec2 b){ vec2 pa=p-a, ba=b-a; float h=clamp(dot(pa,ba)/dot(ba,ba),0.0,1.0); return length(pa-ba*h); }"
    "void main(){ if(uIconMode>0.5){ vec2 p=(vUV-0.5)*2.0; float d=2.0;"
    "if(uIconType<0.5){ d=abs(length(p)-0.30)-0.075; for(int i=0;i<8;i++){ float a=6.2831853*float(i)/8.0; vec2 dir=vec2(cos(a),sin(a)); d=min(d,sdSegment(p,dir*0.48,dir*0.78)-0.045); }}"
    "else if(uIconType<1.5){ float outer=length(p)-0.74; float inner=length(p-vec2(0.38,-0.24))-0.69; d=max(outer,-inner); }"
    "else { vec2 q=p; if(uIconType<2.5){ q=p; } else if(uIconType<3.5){ q.x=-q.x; } else if(uIconType<4.5){ q=vec2(-p.y,p.x); } else { q=vec2(p.y,-p.x); }"
    "d=min(sdSegment(q,vec2(-0.28,-0.40),vec2(0.20,0.0)),sdSegment(q,vec2(0.20,0.0),vec2(-0.28,0.40)))-0.085; }"
    "float aa=max(fwidth(d),0.004); float alpha=1.0-smoothstep(-aa,aa,d); fragColor=vec4(uColor.rgb,uColor.a*alpha*vCoverage); return; }"
    "vec4 sampleColor=texture(uFont,vUV); vec4 solid=vec4(uColor.rgb,uColor.a*vCoverage*mix(1.0,sampleColor.a,uTextMode));"
    "fragColor=mix(solid,sampleColor*uColor*vCoverage,uImageMode); }";

static uint32_t themed_color(uint32_t color) {
    if (!dark_theme) return color;
    const uint32_t alpha = color & 0xff000000u;
    switch (color & 0x00ffffffu) {
        case 0x00fef7ffu: return alpha | 0x00181122u;
        case 0x00f3edf7u: return alpha | 0x0024192du;
        case 0x00ece6f0u: return alpha | 0x0033263du;
        case 0x00eaddffu: return alpha | 0x00562f70u;
        case 0x00e8def8u: return alpha | 0x003d2b49u;
        case 0x006750a4u: return alpha | 0x00d79af0u;
        case 0x0021005du: return alpha | 0x00261330u;
        case 0x001d1b20u: return alpha | 0x00faf4fdu;
        case 0x0049454fu: return alpha | 0x00d8c8e0u;
        case 0x00625b71u: return alpha | 0x00cdbbd7u;
        case 0x007d5260u: return alpha | 0x00f0a0b6u;
        case 0x0079747eu: return alpha | 0x00a895b1u;
        case 0x001d192bu: return alpha | 0x00f0dff8u;
        case 0x00e1dae5u: return alpha | 0x00534260u;
        case 0x00a89cafu: return alpha | 0x007b6c83u;
        case 0x00c62828u: return alpha | 0x00ff8a80u;
        case 0x008069b5u: return alpha | 0x00d79af0u;
        case 0x00ffffffu: return alpha | 0x00261330u;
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

static int load_embedded_font(void) {
    unsigned char *data = (unsigned char *)malloc(cgui_roboto_font_data_size);
    if (data == NULL) return -1;
    memcpy(data, cgui_roboto_font_data, cgui_roboto_font_data_size);
    stbtt_fontinfo font;
    const int offset = stbtt_GetFontOffsetForIndex(data, 0);
    if (offset < 0 || !stbtt_InitFont(&font, data, offset)) { free(data); return -1; }
    const float scale = stbtt_ScaleForPixelHeight(&font, 28.0f);
    uint8_t *atlas = (uint8_t *)calloc((size_t)ATLAS_WIDTH * ATLAS_HEIGHT, 1);
    if (atlas == NULL) { free(data); return -1; }
    memset(glyph_advances, 0, sizeof(glyph_advances));
    memset(glyph_bitmap_x, 0, sizeof(glyph_bitmap_x));
    memset(glyph_bitmap_y, 0, sizeof(glyph_bitmap_y));
    memset(glyph_bitmap_width, 0, sizeof(glyph_bitmap_width));
    memset(glyph_bitmap_height, 0, sizeof(glyph_bitmap_height));
    memset(glyph_x_offsets, 0, sizeof(glyph_x_offsets));
    memset(glyph_y_offsets, 0, sizeof(glyph_y_offsets));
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
        glyph_bitmap_x[index] = (uint8_t)(dest_x - cell_x);
        glyph_bitmap_y[index] = (uint8_t)(dest_y - cell_y);
        glyph_bitmap_width[index] = (uint8_t)glyph_width;
        glyph_bitmap_height[index] = (uint8_t)glyph_height;
        glyph_x_offsets[index] = (int16_t)x_offset;
        glyph_y_offsets[index] = (int16_t)y_offset;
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
    free(loaded_font_data);
    loaded_font_data = data;
    loaded_font = font;
    loaded_font_scale = scale;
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

int cgui_gl_surface_created(AAssetManager *assets) {
    memset(game_images, 0, sizeof(game_images));
    game_image_count = 0;
    if (load_embedded_font() != 0) return -1;
    if (assets != NULL) {
        AConfiguration *configuration = AConfiguration_new();
        if (configuration != NULL) {
            AConfiguration_fromAssetManager(configuration, assets);
            const int32_t dpi = AConfiguration_getDensity(configuration);
            if (dpi > 0 && dpi != ACONFIGURATION_DENSITY_ANY && dpi != ACONFIGURATION_DENSITY_NONE)
                display_density = (float)dpi / 160.0f;
            AConfiguration_delete(configuration);
        }
    }
    if (display_density < 0.5f || display_density > 8.0f) display_density = 1.0f;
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
    icon_mode_uniform = glGetUniformLocation(program, "uIconMode");
    icon_type_uniform = glGetUniformLocation(program, "uIconType");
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
Java_dev_cplus_playground_GlBridge_nativeSurfaceCreated(JNIEnv *env, jclass type, jobject java_assets) {
    (void)type;
    AAssetManager *assets = AAssetManager_fromJava(env, java_assets);
    if (cgui_gl_surface_created(assets) != 0)
        __android_log_print(ANDROID_LOG_ERROR, "Змейка", "Failed to initialize embedded Roboto / OpenGL renderer");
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
    for (int y = 0; y < snake_grid_size; ++y) {
        for (int x = 0; x < snake_grid_size; ++x) {
            int occupied = 0;
            for (int i = 0; i < snake_length; ++i) {
                if (snake_body[i].x == x && snake_body[i].y == y) { occupied = 1; break; }
            }
            if (!occupied) free_cells[count++] = y * snake_grid_size + x;
        }
    }
    if (count == 0) {
        snake_game_over = 1;
        snake_game_over_started_ms = monotonic_milliseconds();
        return;
    }
    const int cell = free_cells[snake_random() % (unsigned)count];
    snake_food_x = cell % snake_grid_size;
    snake_food_y = cell / snake_grid_size;
    snake_food_spawn_ms = monotonic_milliseconds();
}

static void snake_reset(void) {
    snake_length = 3;
    const int y = snake_grid_size / 2;
    snake_body[0] = (SnakeCell){snake_grid_size / 2, y};
    snake_body[1] = (SnakeCell){snake_grid_size / 2 - 1, y};
    snake_body[2] = (SnakeCell){snake_grid_size / 2 - 2, y};
    snake_direction = SNAKE_RIGHT;
    snake_next_direction = SNAKE_RIGHT;
    snake_score = 0;
    snake_game_over = 0;
    snake_waiting = 1;
    snake_head_pulse_ms = 0;
    snake_game_over_started_ms = 0;
    snake_pressed_direction = -1;
    snake_released_direction = -1;
    for (int i = 0; i < snake_length; ++i) snake_previous_body[i] = snake_body[i];
    snake_place_food();
    snake_last_tick_ms = monotonic_milliseconds();
    snake_move_started_ms = snake_last_tick_ms;
}

static void snake_turn(int requested) {
    if (snake_game_over || requested < SNAKE_UP || requested > SNAKE_LEFT) return;
    if (snake_waiting) {
        snake_direction = requested; snake_next_direction = requested; snake_waiting = 0;
        snake_last_tick_ms = monotonic_milliseconds();
        snake_move_started_ms = snake_last_tick_ms;
        return;
    }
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

void cgui_gl_set_new_year(const int settings[14]) {
    pthread_mutex_lock(&state_mutex);
    new_year_enabled = settings[0] != 0;
    new_year_tree_x = settings[1]; new_year_tree_y = settings[2];
    new_year_tree_width = settings[3]; new_year_tree_height = settings[4];
    new_year_tree_tiers = settings[5]; new_year_branch_snow = settings[6] != 0;
    new_year_star = settings[7] != 0; new_year_light_count = settings[8];
    new_year_blink_lights = settings[9] != 0; new_year_snow_count = settings[10];
    new_year_snow_speed = settings[11]; new_year_draw_tree = settings[12] != 0;
    new_year_draw_snow = settings[13] != 0;
    new_year_start_ms = monotonic_milliseconds();
    pthread_mutex_unlock(&state_mutex);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetScene3d(JNIEnv *env, jclass type, jint width, jint height, jint depth, jintArray boxes) {
    (void)type;
    if (width < 0 || height < 0 || depth < 0 || width > 32 || height > 32 || depth > 32) return;
    jsize length = boxes == NULL ? 0 : (*env)->GetArrayLength(env, boxes);
    if (length > 1024 * 7 || length % 7 != 0) return;
    jint packed[1024 * 7];
    if (length > 0) (*env)->GetIntArrayRegion(env, boxes, 0, length, packed);
    if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); return; }
    pthread_mutex_lock(&state_mutex);
    scene3d_enabled = width > 0 && height > 0 && depth > 0;
    scene3d_width = width; scene3d_height = height; scene3d_depth = depth;
    if (!scene3d_enabled) fps_camera_enabled = 0;
    scene3d_box_count = length / 7;
    for (int i = 0; i < scene3d_box_count; ++i) {
        const int at = i * 7;
        scene3d_boxes[i] = (CguiBox3D){packed[at], packed[at+1], packed[at+2], packed[at+3], packed[at+4], packed[at+5], (uint32_t)packed[at+6]};
    }
    pthread_mutex_unlock(&state_mutex);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetCamera3d(JNIEnv *env, jclass type, jint enabled, jint x, jint y, jint z, jint yaw) {
    (void)env; (void)type;
    pthread_mutex_lock(&state_mutex);
    const int next_enabled = enabled != 0 && scene3d_enabled;
    if (next_enabled && !fps_camera_enabled) fps_camera_smooth_initialized = 0;
    fps_camera_enabled = next_enabled;
    fps_camera_x = x; fps_camera_y = y; fps_camera_z = z; fps_camera_yaw = yaw;
    if (!next_enabled) fps_camera_smooth_initialized = 0;
    pthread_mutex_unlock(&state_mutex);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetNewYear(JNIEnv *env, jclass type, jintArray settings) {
    (void)type;
    if (settings == NULL || (*env)->GetArrayLength(env, settings) < 14) return;
    jint values[14];
    (*env)->GetIntArrayRegion(env, settings, 0, 14, values);
    if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); return; }
    cgui_gl_set_new_year((const int *)values);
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
        snake_pressed_direction = -1;
        for (int direction = 0; direction < 4; ++direction) {
            const UiRect bounds = snake_dpad_bounds[direction];
            if (logical_x >= bounds.left && logical_x <= bounds.right &&
                logical_y >= bounds.top && logical_y <= bounds.bottom) {
                snake_pressed_direction = direction;
                snake_button_press_started_ms = monotonic_milliseconds();
                break;
            }
        }
        pthread_mutex_unlock(&state_mutex);
        return 1;
    }
    if (action == 3) {
        snake_touch_active = 0;
        if (snake_pressed_direction >= 0) {
            snake_released_direction = snake_pressed_direction;
            snake_button_release_started_ms = monotonic_milliseconds();
        }
        snake_pressed_direction = -1;
        pthread_mutex_unlock(&state_mutex);
        return 1;
    }
    if (action != 1 || !snake_touch_active) { pthread_mutex_unlock(&state_mutex); return 1; }
    snake_touch_active = 0;
    if (snake_pressed_direction >= 0) {
        snake_released_direction = snake_pressed_direction;
        snake_button_release_started_ms = monotonic_milliseconds();
    }
    snake_pressed_direction = -1;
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
    if (tab >= 0 && tab <= 2) ui_tab = tab;
    ui_scroll_y = 0.0f;
    pthread_mutex_unlock(&state_mutex);
}

void cgui_gl_scroll(float delta_pixels, int width, int height) {
    if (width <= 0 || height <= 0) return;
    const float scale = display_density > 0.0f ? display_density : 1.0f;
    pthread_mutex_lock(&state_mutex);
    ui_scroll_y += delta_pixels / scale;
    if (ui_scroll_y < 0.0f) ui_scroll_y = 0.0f;
    if (ui_scroll_y > 900.0f) ui_scroll_y = 900.0f;
    pthread_mutex_unlock(&state_mutex);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeScroll(JNIEnv *env, jclass type, jfloat delta, jint width, jint height) {
    (void)env; (void)type;
    cgui_gl_scroll(delta, width, height);
}

void cgui_gl_set_filter(int filter) {
    pthread_mutex_lock(&state_mutex);
    if (filter >= 0 && filter <= 2) ui_filter = filter;
    pthread_mutex_unlock(&state_mutex);
}

void cgui_gl_set_system_dark_theme(int dark) {
    pthread_mutex_lock(&state_mutex);
    dark_theme = dark != 0;
    cgui_set_system_theme_override(dark ? CGUI_SYSTEM_THEME_DARK : CGUI_SYSTEM_THEME_LIGHT);
    pthread_mutex_unlock(&state_mutex);
}

void cgui_gl_set_safe_insets(int top_px, int bottom_px) {
    pthread_mutex_lock(&state_mutex);
    system_safe_top_px = top_px > 0 ? top_px : 0;
    system_safe_bottom_px = bottom_px > 0 ? bottom_px : 0;
    pthread_mutex_unlock(&state_mutex);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetFilter(JNIEnv *env, jclass type, jint filter) {
    (void)env; (void)type;
    cgui_gl_set_filter((int)filter);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetSystemDarkTheme(JNIEnv *env, jclass type, jboolean dark) {
    (void)env; (void)type;
    cgui_gl_set_system_dark_theme(dark ? 1 : 0);
}

JNIEXPORT void JNICALL
Java_dev_cplus_playground_GlBridge_nativeSetSafeInsets(JNIEnv *env, jclass type, jint top_px, jint bottom_px) {
    (void)env; (void)type;
    cgui_gl_set_safe_insets((int)top_px, (int)bottom_px);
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

static void submit_face(const float points[4][2], uint32_t color) {
    color = themed_color(color);
    GLfloat vertices[30];
    const int order[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; ++i) {
        int p = order[i];
        vertices[i * 5] = 2.0f * points[p][0] / (float)screen_width - 1.0f;
        vertices[i * 5 + 1] = 1.0f - 2.0f * points[p][1] / (float)screen_height;
        vertices[i * 5 + 2] = 0.0f; vertices[i * 5 + 3] = 0.0f; vertices[i * 5 + 4] = 1.0f;
    }
    const GLfloat rgba[] = {((color >> 16) & 255) / 255.0f, ((color >> 8) & 255) / 255.0f, (color & 255) / 255.0f, ((color >> 24) & 255) / 255.0f};
    glUniform4fv(color_uniform, 1, rgba); glUniform1f(text_mode_uniform, 0.0f); glUniform1f(image_mode_uniform, 0.0f); glUniform1f(icon_mode_uniform, 0.0f);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, font_texture);
    const GLsizei stride = 5 * (GLsizei)sizeof(GLfloat);
    glVertexAttribPointer((GLuint)position_attribute, 2, GL_FLOAT, GL_FALSE, stride, vertices);
    glVertexAttribPointer((GLuint)uv_attribute, 2, GL_FLOAT, GL_FALSE, stride, vertices + 2);
    glVertexAttribPointer((GLuint)coverage_attribute, 1, GL_FLOAT, GL_FALSE, stride, vertices + 4);
    glEnableVertexAttribArray((GLuint)position_attribute); glEnableVertexAttribArray((GLuint)uv_attribute); glEnableVertexAttribArray((GLuint)coverage_attribute);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

static void project_scene3d(float x, float y, float z, float ox, float oy, float sx, float cell, float sy, float *screen_x, float *screen_y) {
    *screen_x = ox + (x - z) * sx;
    *screen_y = oy + (x + z) * cell * 0.25f - y * sy;
}

static void submit_scene3d_line(float x1, float y1, float x2, float y2, float thickness, uint32_t color) {
    const float dx = x2 - x1, dy = y2 - y1;
    const float length = sqrtf(dx * dx + dy * dy);
    if (length < 0.01f) return;
    const float px = -dy * thickness * 0.5f / length;
    const float py = dx * thickness * 0.5f / length;
    const float points[4][2] = {{x1 + px, y1 + py}, {x2 + px, y2 + py}, {x2 - px, y2 - py}, {x1 - px, y1 - py}};
    submit_face(points, color);
}

static void draw_scene3d_edge(float x1, float y1, float z1, float x2, float y2, float z2,
                              float ox, float oy, float sx, float cell, float sy, float thickness, uint32_t color) {
    float px1, py1, px2, py2;
    project_scene3d(x1, y1, z1, ox, oy, sx, cell, sy, &px1, &py1);
    project_scene3d(x2, y2, z2, ox, oy, sx, cell, sy, &px2, &py2);
    submit_scene3d_line(px1, py1, px2, py2, thickness, color);
}

#define MAX_FPS_FACES (1024 * 6)
typedef struct { float points[4][2]; float depth; uint32_t color; } FpsFace;
static FpsFace fps_faces[MAX_FPS_FACES];
static int fps_face_count;

static int compare_fps_faces(const void *left, const void *right) {
    const FpsFace *a = (const FpsFace *)left, *b = (const FpsFace *)right;
    return (a->depth < b->depth) - (a->depth > b->depth); // painter order: far to near
}

static uint32_t fps_shade(uint32_t color, float factor) {
    uint32_t r = (uint32_t)(((color >> 16) & 255u) * factor);
    uint32_t g = (uint32_t)(((color >> 8) & 255u) * factor);
    uint32_t b = (uint32_t)((color & 255u) * factor);
    if (r > 255u) r = 255u; if (g > 255u) g = 255u; if (b > 255u) b = 255u;
    return 0xff000000u | (r << 16) | (g << 8) | b;
}

static int fps_project(float x, float y, float z, float cam_x, float cam_y, float cam_z,
                       float sin_yaw, float cos_yaw, float focal, float center_x, float center_y,
                       float *screen_x, float *screen_y, float *depth_out) {
    const float dx = x - cam_x, dy = y - cam_y, dz = z - cam_z;
    const float depth = dx * sin_yaw + dz * cos_yaw;
    if (depth < 0.12f) return 0;
    const float side = dx * cos_yaw - dz * sin_yaw;
    *screen_x = center_x + side * focal / depth;
    *screen_y = center_y - dy * focal / depth;
    *depth_out = depth;
    return 1;
}

static void render_scene3d_fps(float width, float height, float scale) {
    if (!fps_camera_smooth_initialized) {
        fps_camera_smooth_x = (float)fps_camera_x; fps_camera_smooth_y = (float)fps_camera_y;
        fps_camera_smooth_z = (float)fps_camera_z; fps_camera_smooth_yaw = (float)fps_camera_yaw;
        fps_camera_smooth_initialized = 1;
    } else {
        const float yaw_delta = fmodf((float)fps_camera_yaw - fps_camera_smooth_yaw + 540.0f, 360.0f) - 180.0f;
        fps_camera_smooth_x += ((float)fps_camera_x - fps_camera_smooth_x) * 0.12f;
        fps_camera_smooth_y += ((float)fps_camera_y - fps_camera_smooth_y) * 0.12f;
        fps_camera_smooth_z += ((float)fps_camera_z - fps_camera_smooth_z) * 0.12f;
        fps_camera_smooth_yaw += yaw_delta * 0.12f;
        if (fps_camera_smooth_yaw < 0.0f) fps_camera_smooth_yaw += 360.0f;
        if (fps_camera_smooth_yaw >= 360.0f) fps_camera_smooth_yaw -= 360.0f;
    }
    const float cam_x = fps_camera_smooth_x, cam_y = fps_camera_smooth_y, cam_z = fps_camera_smooth_z;
    const float angle = fps_camera_smooth_yaw * 0.01745329251994329577f;
    const float sin_yaw = sinf(angle), cos_yaw = cosf(angle);
    const float focal = fminf(width, height) * 0.92f;
    const float center_x = width * 0.5f, center_y = height * 0.46f;
    const float sky[4][2] = {{0,0},{width,0},{width,height * 0.53f},{0,height * 0.53f}};
    const float floor[4][2] = {{0,height * 0.53f},{width,height * 0.53f},{width,height},{0,height}};
    glDisable(GL_SCISSOR_TEST);
    submit_face(sky, 0xff172b43u);
    submit_face(floor, 0xff3c3b36u);
    fps_face_count = 0;

    const float face_points[6][4][3] = {
        {{0,1,0},{1,1,0},{1,1,1},{0,1,1}}, // top
        {{0,0,1},{1,0,1},{1,0,0},{0,0,0}}, // bottom
        {{1,0,0},{1,0,1},{1,1,1},{1,1,0}}, // +X
        {{0,0,1},{0,0,0},{0,1,0},{0,1,1}}, // -X
        {{0,0,1},{1,0,1},{1,1,1},{0,1,1}}, // +Z
        {{1,0,0},{0,0,0},{0,1,0},{1,1,0}}  // -Z
    };
    const float normals[6][3] = {{0,1,0},{0,-1,0},{1,0,0},{-1,0,0},{0,0,1},{0,0,-1}};
    const float shades[6] = {1.18f,0.42f,0.72f,0.78f,0.88f,0.62f};
    for (int box_index = 0; box_index < scene3d_box_count; ++box_index) {
        const CguiBox3D *box = &scene3d_boxes[box_index];
        if (box->y == 0 && box->height == 1 && box->width >= scene3d_width && box->depth >= scene3d_depth) continue;
        const float dims[3] = {(float)box->width,(float)box->height,(float)box->depth};
        const float origin[3] = {(float)box->x,(float)box->y,(float)box->z};
        const float center[3] = {origin[0]+dims[0]*0.5f,origin[1]+dims[1]*0.5f,origin[2]+dims[2]*0.5f};
        for (int face = 0; face < 6 && fps_face_count < MAX_FPS_FACES; ++face) {
            const float toward_x = cam_x-center[0], toward_y = cam_y-center[1], toward_z = cam_z-center[2];
            if (normals[face][0]*toward_x + normals[face][1]*toward_y + normals[face][2]*toward_z <= 0.0f) continue;
            FpsFace projected = {0}; float depth_sum = 0.0f; int visible = 1;
            for (int corner = 0; corner < 4; ++corner) {
                const float px = origin[0] + face_points[face][corner][0]*dims[0];
                const float py = origin[1] + face_points[face][corner][1]*dims[1];
                const float pz = origin[2] + face_points[face][corner][2]*dims[2];
                float point_depth = 0.0f;
                if (!fps_project(px,py,pz,cam_x,cam_y,cam_z,sin_yaw,cos_yaw,focal,center_x,center_y,
                                 &projected.points[corner][0],&projected.points[corner][1],&point_depth)) { visible = 0; break; }
                depth_sum += point_depth;
            }
            if (!visible) continue;
            projected.depth = depth_sum * 0.25f;
            projected.color = fps_shade(box->color, shades[face]);
            fps_faces[fps_face_count++] = projected;
        }
    }
    qsort(fps_faces, (size_t)fps_face_count, sizeof(fps_faces[0]), compare_fps_faces);
    for (int i = 0; i < fps_face_count; ++i) submit_face(fps_faces[i].points, fps_faces[i].color);

    // A few converging ground lines suggest depth without hundreds of per-tile draw calls.
    const uint32_t ground_grid = 0xff77766du;
    for (int row = 1; row <= 4; ++row) {
        const float t = (float)row / 4.0f;
        const float y = center_y + (height - center_y) * t * t;
        submit_scene3d_line(0.0f, y, width, y, 1.0f * scale, ground_grid);
    }
    for (int ray = -3; ray <= 3; ++ray) {
        const float bottom_x = center_x + (float)ray * width * 0.17f;
        submit_scene3d_line(center_x, center_y + height * 0.07f, bottom_x, height, 1.0f * scale, ground_grid);
    }

    const float crosshair_x = center_x, crosshair_y = center_y;
    submit_scene3d_line(crosshair_x-7.0f*scale,crosshair_y,crosshair_x-2.0f*scale,crosshair_y,2.0f*scale,0xffe8f3ffu);
    submit_scene3d_line(crosshair_x+2.0f*scale,crosshair_y,crosshair_x+7.0f*scale,crosshair_y,2.0f*scale,0xffe8f3ffu);
    submit_scene3d_line(crosshair_x,crosshair_y-7.0f*scale,crosshair_x,crosshair_y-2.0f*scale,2.0f*scale,0xffe8f3ffu);
    submit_scene3d_line(crosshair_x,crosshair_y+2.0f*scale,crosshair_x,crosshair_y+7.0f*scale,2.0f*scale,0xffe8f3ffu);
    text_line("C+ MINI FPS", 14.0f*scale, 14.0f*scale, 13.0f*scale, width-28.0f*scale, 0xffdcecffu);
}

static void render_scene3d(float width, float height, float scale) {
    if (fps_camera_enabled) { render_scene3d_fps(width, height, scale); return; }
    const float cell = fminf(width / (scene3d_width + scene3d_depth + 2.0f), height * 0.60f / (scene3d_height * 0.58f + (scene3d_width + scene3d_depth) * 0.25f + 2.0f));
    const float sx = cell * 0.48f, sy = cell * 0.58f;
    const float ox = width * 0.5f - (scene3d_width - scene3d_depth) * sx * 0.5f;
    const float center_y = height * 0.28f;
    const float oy = center_y + scene3d_height * sy * 0.5f - (scene3d_width + scene3d_depth) * cell * 0.125f;
    const uint32_t grid_color = dark_theme ? 0xff697487u : 0xffb5bfccu;
    const uint32_t edge_color = dark_theme ? 0xffc1caddu : 0xff667487u;
    rounded_rectangle(width * 0.06f, height * 0.06f, width * 0.88f, height * 0.78f, 22.0f * scale, dark_theme ? 0xff211b2a : 0xfff7f2fa);

    // An explicit floor grid and a wireframe ceiling show all three scene bounds.
    for (int x = 0; x <= scene3d_width; ++x)
        draw_scene3d_edge((float)x, 0, 0, (float)x, 0, (float)scene3d_depth, ox, oy, sx, cell, sy, 1.35f * scale, grid_color);
    for (int z = 0; z <= scene3d_depth; ++z)
        draw_scene3d_edge(0, 0, (float)z, (float)scene3d_width, 0, (float)z, ox, oy, sx, cell, sy, 1.35f * scale, grid_color);
    draw_scene3d_edge(0, (float)scene3d_height, 0, (float)scene3d_width, (float)scene3d_height, 0, ox, oy, sx, cell, sy, 2.2f * scale, edge_color);
    draw_scene3d_edge((float)scene3d_width, (float)scene3d_height, 0, (float)scene3d_width, (float)scene3d_height, (float)scene3d_depth, ox, oy, sx, cell, sy, 2.2f * scale, edge_color);
    draw_scene3d_edge((float)scene3d_width, (float)scene3d_height, (float)scene3d_depth, 0, (float)scene3d_height, (float)scene3d_depth, ox, oy, sx, cell, sy, 2.2f * scale, edge_color);
    draw_scene3d_edge(0, (float)scene3d_height, (float)scene3d_depth, 0, (float)scene3d_height, 0, ox, oy, sx, cell, sy, 2.2f * scale, edge_color);
    for (int corner = 0; corner < 4; ++corner) {
        const float x = (corner & 1) ? (float)scene3d_width : 0.0f;
        const float z = (corner & 2) ? (float)scene3d_depth : 0.0f;
        draw_scene3d_edge(x, 0, z, x, (float)scene3d_height, z, ox, oy, sx, cell, sy, 2.2f * scale, edge_color);
    }
    for (int i = 0; i < scene3d_box_count; ++i) {
        const CguiBox3D *b = &scene3d_boxes[i];
        float x0 = ox + (b->x - b->z) * sx, y0 = oy + (b->x + b->z) * cell * 0.25f - b->y * sy;
        float dx = b->width * sx, dz = b->depth * sx, dy = b->height * sy;
        float top[4][2] = {{x0, y0-dy}, {x0+dx, y0-dy+dx*0.52f}, {x0+dx-dz, y0-dy+(dx+dz)*0.52f}, {x0-dz, y0-dy+dz*0.52f}};
        float right[4][2] = {{x0+dx, y0-dy+dx*0.52f}, {x0+dx-dz, y0-dy+(dx+dz)*0.52f}, {x0+dx-dz, y0+(dx+dz)*0.52f}, {x0+dx, y0+dx*0.52f}};
        float left[4][2] = {{x0-dz, y0-dy+dz*0.52f}, {x0+dx-dz, y0-dy+(dx+dz)*0.52f}, {x0+dx-dz, y0+(dx+dz)*0.52f}, {x0-dz, y0+dz*0.52f}};
        uint32_t c = 0xff000000u | (b->color & 0xffffffu);
        uint32_t top_c = 0xff000000u | ((((c >> 16) & 255u) * 11u / 10u > 255u ? 255u : ((c >> 16) & 255u) * 11u / 10u) << 16) | ((((c >> 8) & 255u) * 11u / 10u > 255u ? 255u : ((c >> 8) & 255u) * 11u / 10u) << 8) | ((c & 255u) * 11u / 10u > 255u ? 255u : (c & 255u) * 11u / 10u);
        submit_face(left, c); submit_face(right, (c & 0xff000000u) | ((c & 0xfefefeu) >> 1)); submit_face(top, top_c);
    }
    text_line("3D GRID", width * 0.10f, height * 0.10f, 12.0f * scale, width * 0.7f, 0xffaeb8c8);
}

void cgui_gl_clear_images(void) {
    for (unsigned i = 0; i < game_image_count; ++i) {
        if (game_images[i].texture != 0) glDeleteTextures(1, &game_images[i].texture);
    }
    memset(game_images, 0, sizeof(game_images));
    game_image_count = 0;
}

int cgui_gl_set_image(int x, int y, int width, int height, int bitmap_width, int bitmap_height, const uint32_t *pixels, int nearest_filter) {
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
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, nearest_filter ? GL_NEAREST : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, nearest_filter ? GL_NEAREST : GL_LINEAR);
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
                                                    jint bitmap_width, jint bitmap_height, jintArray pixels, jboolean nearest_filter) {
    (void)type;
    if (pixels == NULL || bitmap_width <= 0 || bitmap_height <= 0) return -1;
    const jsize length = (*env)->GetArrayLength(env, pixels);
    const int64_t expected = (int64_t)bitmap_width * (int64_t)bitmap_height;
    if (expected <= 0 || expected > 16 * 1024 * 1024 || length < expected) return -1;
    jint *data = (*env)->GetIntArrayElements(env, pixels, NULL);
    if (data == NULL) return -1;
    const int result = cgui_gl_set_image(x, y, width, height, bitmap_width, bitmap_height, (const uint32_t *)data, nearest_filter == JNI_TRUE);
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

static int append_text_glyph(float pen_x, float line_top, float size, unsigned index) {
    if (index >= 703 || glyph_bitmap_width[index] == 0 || glyph_bitmap_height[index] == 0) return 1;
    if (text_vertices_used + TEXT_VERTEX_FLOATS > text_vertices_capacity) {
        size_t capacity = text_vertices_capacity == 0 ? TEXT_VERTEX_FLOATS : text_vertices_capacity;
        while (capacity < text_vertices_used + TEXT_VERTEX_FLOATS) capacity *= 2;
        GLfloat *grown = (GLfloat *)realloc(text_vertices, capacity * sizeof(GLfloat));
        if (grown == NULL) return 0;
        text_vertices = grown;
        text_vertices_capacity = capacity;
    }
    const float font_ratio = size / 28.0f;
    const float x = pen_x + (float)glyph_x_offsets[index] * font_ratio;
    const float baseline_y = line_top + 31.0f * font_ratio;
    const float y = baseline_y + (float)glyph_y_offsets[index] * font_ratio;
    const float width = (float)glyph_bitmap_width[index] * font_ratio;
    const float height = (float)glyph_bitmap_height[index] * font_ratio;
    const GLfloat x0 = 2.0f * x / (float)screen_width - 1.0f;
    const GLfloat x1 = 2.0f * (x + width) / (float)screen_width - 1.0f;
    const GLfloat y0 = 1.0f - 2.0f * y / (float)screen_height;
    const GLfloat y1 = 1.0f - 2.0f * (y + height) / (float)screen_height;
    const float cell_x = (float)((index % ATLAS_COLUMNS) * ATLAS_CELL_W);
    const float cell_y = (float)((index / ATLAS_COLUMNS) * ATLAS_CELL_H);
    const float u0 = (cell_x + glyph_bitmap_x[index] + 0.5f) / ATLAS_WIDTH;
    const float u1 = (cell_x + glyph_bitmap_x[index] + glyph_bitmap_width[index] - 0.5f) / ATLAS_WIDTH;
    const float v0 = (cell_y + glyph_bitmap_y[index] + 0.5f) / ATLAS_HEIGHT;
    const float v1 = (cell_y + glyph_bitmap_y[index] + glyph_bitmap_height[index] - 0.5f) / ATLAS_HEIGHT;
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

static float glyph_pair_kerning(unsigned left, unsigned right, float size) {
    if (loaded_font_data == NULL || left == 0 || right == 0) return 0.0f;
    const int font_units = stbtt_GetCodepointKernAdvance(&loaded_font, (int)left, (int)right);
    return (float)font_units * loaded_font_scale * size / 28.0f;
}

static float measure_text_width(const char *text, float size) {
    if (text == NULL) return 0.0f;
    size *= NATIVE_TEXT_SCALE;
    const unsigned char *cursor = (const unsigned char *)text;
    float current = 0.0f, maximum = 0.0f;
    unsigned previous = 0;
    while (*cursor != 0) {
        const unsigned cp = utf8_next(&cursor);
        if (cp == '\n') {
            if (current > maximum) maximum = current;
            current = 0.0f;
            previous = 0;
        } else {
            current += glyph_pair_kerning(previous, cp, size) + glyph_advance_for_codepoint(cp, size);
            previous = cp;
        }
    }
    return current > maximum ? current : maximum;
}

static void text_line(const char *text, float x, float y, float size, float max_width, uint32_t color) {
    if (text == NULL || font_alpha == NULL || screen_width <= 0 || screen_height <= 0) return;
    size *= NATIVE_TEXT_SCALE;
    color = themed_color(color);
    const unsigned char *cursor = (const unsigned char *)text;
    const float origin_x = x;
    unsigned previous = 0;
    text_vertices_used = 0;
    while (*cursor != 0) {
        const unsigned cp = utf8_next(&cursor);
        if (cp == '\n') { x = origin_x; y += size * 1.35f; previous = 0; continue; }
        const float kerning = glyph_pair_kerning(previous, cp, size);
        const float advance = glyph_advance_for_codepoint(cp, size);
        if (x > origin_x && x + kerning + advance > origin_x + max_width) {
            x = origin_x;
            y += size * 1.35f;
            previous = 0;
        }
        x += previous != 0 ? kerning : 0.0f;
        if (!append_text_glyph(x, y, size, glyph_index(cp))) break;
        x += advance;
        previous = cp;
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
    // The source glyph atlas uses a baseline at 31px for a 28px font.
    const float text_top = baseline_y - size * NATIVE_TEXT_SCALE * (31.0f / 28.0f);
    text_line(text, center_x - width / 2.0f, text_top, size, max_width, color);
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
    if (next.x < 0 || next.x >= snake_grid_size || next.y < 0 || next.y >= snake_grid_size) {
        snake_game_over = 1; snake_game_over_started_ms = now; return;
    }
    const int grow = next.x == snake_food_x && next.y == snake_food_y;
    const int check_count = snake_length - (grow ? 0 : 1);
    for (int i = 0; i < check_count; ++i) {
        if (snake_body[i].x == next.x && snake_body[i].y == next.y) {
            snake_game_over = 1; snake_game_over_started_ms = now; return;
        }
    }
    const int previous_length = snake_length;
    for (int i = 0; i < previous_length; ++i) snake_previous_body[i] = snake_body[i];
    if (grow && snake_length < SNAKE_MAX_CELLS) ++snake_length;
    for (int i = snake_length - 1; i > 0; --i) snake_body[i] = snake_body[i - 1];
    snake_body[0] = next;
    snake_move_started_ms = snake_last_tick_ms;
    if (snake_length > previous_length) snake_previous_body[snake_length - 1] = snake_body[snake_length - 1];
    if (grow) {
        ++snake_score;
        snake_head_pulse_ms = now;
        snake_place_food();
    }
}

static float animation_progress(uint64_t now, uint64_t start, float duration_ms) {
    if (start == 0 || now <= start || duration_ms <= 0.0f) return 0.0f;
    const float progress = (float)(now - start) / duration_ms;
    return progress > 1.0f ? 1.0f : progress;
}

static uint32_t color_with_opacity(uint32_t color, float opacity) {
    if (opacity < 0.0f) opacity = 0.0f;
    if (opacity > 1.0f) opacity = 1.0f;
    const uint32_t alpha = (uint32_t)lroundf((float)((color >> 24) & 0xffu) * opacity);
    return (color & 0x00ffffffu) | (alpha << 24);
}

static uint32_t blend_rgb(uint32_t from, uint32_t to, float amount) {
    if (amount < 0.0f) amount = 0.0f;
    if (amount > 1.0f) amount = 1.0f;
    uint32_t result = from & 0xff000000u;
    for (int shift = 0; shift <= 16; shift += 8) {
        const float a = (float)((from >> shift) & 0xffu);
        const float b = (float)((to >> shift) & 0xffu);
        result |= (uint32_t)lroundf(a + (b - a) * amount) << shift;
    }
    return result;
}

static void render_snake(float width, float height, float scale) {
    snake_tick();
    const uint64_t frame_time = monotonic_milliseconds();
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
    const uint32_t background = themed_color(surface);
    glClearColor(((background >> 16) & 255)/255.0f, ((background >> 8) & 255)/255.0f, (background & 255)/255.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    const float pad = 16.0f;
    const float safe_top = (float)system_safe_top_px / scale;
    const float safe_bottom = (float)system_safe_bottom_px / scale;
    rectangle(0, 0, width, (safe_top + 64.0f) * scale, surface_container);
    text_line("Змейка", pad * scale, (safe_top + 20.0f) * scale, 21.0f * scale,
              (logical_width - pad * 2.0f) * scale, on_surface);

    rounded_rectangle(pad * scale, (safe_top + 76.0f) * scale, (logical_width - pad * 2) * scale, 60.0f * scale, 20.0f * scale, surface_container);
    text_line("СЧЁТ", (pad + 16.0f) * scale, (safe_top + 91.0f) * scale, 11.0f * scale, 72.0f * scale, on_variant);
    char score[32];
    (void)snprintf(score, sizeof(score), "%d", snake_score);
    text_line(score, (pad + 16.0f) * scale, (safe_top + 107.0f) * scale, 18.0f * scale, 75.0f * scale, primary);
    text_line("Свайпай или нажимай стрелки", (pad + 115.0f) * scale, (safe_top + 96.0f) * scale, 12.0f * scale, (logical_width - pad * 2 - 130.0f) * scale, on_variant);

    const float top = safe_top + 145.0f;
    const float available_height = logical_height - safe_bottom - top - 205.0f;
    const float available_width = logical_width - pad * 2.0f;
    float cell = available_width / (float)snake_grid_size;
    if (available_height / (float)snake_grid_size < cell) cell = available_height / (float)snake_grid_size;
    if (cell < 8.0f) cell = 8.0f;
    const float board_width = cell * (float)snake_grid_size;
    const float board_height = cell * (float)snake_grid_size;
    const float board_x = (logical_width - board_width) * 0.5f;
    float board_y = top + (available_height - board_height) * 0.5f;
    if (board_y < safe_top + 138.0f) board_y = safe_top + 138.0f;
    rectangle(board_x * scale, board_y * scale, board_width * scale, board_height * scale, surface_high);
    for (int col = 1; col < snake_grid_size; ++col)
        rectangle((board_x + col * cell) * scale, board_y * scale, 0.7f * scale, board_height * scale, 0xffa89caf);
    for (int row = 1; row < snake_grid_size; ++row)
        rectangle(board_x * scale, (board_y + row * cell) * scale, board_width * scale, 0.7f * scale, 0xffa89caf);

    float food_progress = animation_progress(frame_time, snake_food_spawn_ms, 220.0f);
    const float food_overshoot = food_progress - 1.0f;
    const float food_scale = 1.0f + 2.701f * food_overshoot * food_overshoot * food_overshoot
                             + 1.701f * food_overshoot * food_overshoot;
    const float food_size = cell * 0.72f * food_scale;
    rounded_rectangle((board_x + (snake_food_x + 0.5f) * cell - food_size * 0.5f) * scale,
                      (board_y + (snake_food_y + 0.5f) * cell - food_size * 0.5f) * scale,
                      food_size * scale, food_size * scale,
                      food_size * 0.5f * scale, 0xffc62828);
    float move_progress = animation_progress(frame_time, snake_move_started_ms, 145.0f);
    for (int i = snake_length - 1; i >= 0; --i) {
        const float grid_x = (float)snake_previous_body[i].x +
                             ((float)snake_body[i].x - (float)snake_previous_body[i].x) * move_progress;
        const float grid_y = (float)snake_previous_body[i].y +
                             ((float)snake_body[i].y - (float)snake_previous_body[i].y) * move_progress;
        const float inset = cell * (i == 0 ? 0.08f : 0.14f);
        const uint32_t color = i == 0 ? primary : 0xff8069b5;
        float segment_size = cell - inset * 2.0f;
        if (i == 0 && snake_head_pulse_ms != 0) {
            const float pulse = animation_progress(frame_time, snake_head_pulse_ms, 220.0f);
            segment_size *= 1.0f + 0.22f * sinf(pulse * 3.14159265f) * (1.0f - pulse);
        }
        const float segment_x = (board_x + (grid_x + 0.5f) * cell - segment_size * 0.5f) * scale;
        const float segment_y = (board_y + (grid_y + 0.5f) * cell - segment_size * 0.5f) * scale;
        segment_size *= scale;
        if (i == 0) rounded_rectangle(segment_x, segment_y, segment_size, segment_size, cell * 0.28f * scale, color);
        else rectangle(segment_x, segment_y, segment_size, segment_size, color);
    }

    const float button = 54.0f;
    const float gap = 8.0f;
    rounded_rectangle(pad * scale, (logical_height - safe_bottom - 150.0f) * scale,
                      (logical_width - 2.0f * pad) * scale, 134.0f * scale,
                      22.0f * scale, surface_container);
    const float cx = logical_width * 0.5f;
    const float cy = logical_height - safe_bottom - 76.0f;
    const float button_x[] = {cx - button/2, cx + gap, cx - button/2, cx - button - gap};
    const float button_y[] = {cy - button - gap, cy - button/2, cy, cy - button/2};
    const int arrow_icons[] = {CGUI_ICON_CHEVRON_UP, CGUI_ICON_CHEVRON_RIGHT,
                               CGUI_ICON_CHEVRON_DOWN, CGUI_ICON_CHEVRON_LEFT};
    for (int direction = 0; direction < 4; ++direction) {
        snake_dpad_bounds[direction] = (UiRect){button_x[direction], button_y[direction], button_x[direction] + button, button_y[direction] + button};
        const uint32_t normal_fill = direction == snake_next_direction && !snake_game_over ? primary_container : surface_high;
        const uint32_t normal_ink = direction == snake_next_direction && !snake_game_over ? on_primary_container : primary;
        float press_amount = 0.0f;
        if (snake_pressed_direction == direction) {
            const float t = animation_progress(frame_time, snake_button_press_started_ms, 80.0f);
            press_amount = t * t * (3.0f - 2.0f * t);
        } else if (snake_released_direction == direction) {
            const float t = animation_progress(frame_time, snake_button_release_started_ms, 110.0f);
            press_amount = 1.0f - t * t * (3.0f - 2.0f * t);
            if (t >= 1.0f) snake_released_direction = -1;
        }
        const float button_scale = 1.0f - 0.08f * press_amount;
        const float rendered_size = button * button_scale;
        const float rendered_x = button_x[direction] + (button - rendered_size) * 0.5f;
        const float rendered_y = button_y[direction] + (button - rendered_size) * 0.5f;
        const uint32_t fill = blend_rgb(normal_fill, 0xffc8b4e9u, press_amount);
        const uint32_t ink = blend_rgb(normal_ink, 0xff3e2c65u, press_amount);
        const float button_radius = rendered_size * 0.5f * (float)snake_button_roundness / 100.0f;
        rounded_rectangle(rendered_x * scale, rendered_y * scale,
                          rendered_size * scale, rendered_size * scale, button_radius * scale, fill);
        draw_sdf_icon((button_x[direction] + button * 0.5f) * scale,
                      (button_y[direction] + button * 0.5f) * scale,
                      26.0f * scale * button_scale, arrow_icons[direction], ink);
    }

    if (snake_game_over || snake_waiting) {
        const float card_width = fmaxf(0.0f, fminf(board_width - 16.0f, 360.0f));
        const float card_height = 116.0f;
        const float card_x = (logical_width - card_width) * 0.5f;
        const float card_y = board_y + (board_height - card_height) * 0.5f;
        const float modal_progress = snake_game_over
                ? animation_progress(frame_time, snake_game_over_started_ms, 180.0f) : 1.0f;
        const float modal_offset = snake_game_over ? 18.0f * (1.0f - modal_progress) : 0.0f;
        rectangle(board_x * scale, board_y * scale, board_width * scale, board_height * scale,
                  color_with_opacity(0x66fef7ffu, modal_progress));
        rounded_rectangle(card_x * scale, (card_y + modal_offset) * scale,
                          card_width * scale, card_height * scale, 26.0f * scale,
                          color_with_opacity(primary_container, modal_progress));
        draw_centered_text(snake_game_over ? "ИГРА ОКОНЧЕНА" : "СВАЙПНИ, ЧТОБЫ НАЧАТЬ",
                           logical_width * 0.5f * scale, (card_y + modal_offset + 40.0f) * scale,
                           snake_game_over ? 19.0f * scale : 16.0f * scale,
                           (card_width - 24.0f) * scale, color_with_opacity(on_primary_container, modal_progress));
        char result[72];
        if (snake_game_over) (void)snprintf(result, sizeof(result), "Счёт: %d · касание — рестарт", snake_score);
        else (void)snprintf(result, sizeof(result), "Счёт: 0 · стрелка или свайп");
        draw_centered_text(result, logical_width * 0.5f * scale, (card_y + modal_offset + 72.0f) * scale,
                           11.0f * scale, (card_width - 24.0f) * scale,
                           color_with_opacity(on_primary_container, modal_progress));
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
    size *= NATIVE_TEXT_SCALE;
    const unsigned char *cursor = (const unsigned char *)text;
    unsigned lines = 1;
    float line_width = 0.0f;
    unsigned previous = 0;
    while (*cursor != 0) {
        const unsigned cp = utf8_next(&cursor);
        if (cp == '\n') { ++lines; line_width = 0.0f; previous = 0; continue; }
        const float kern = glyph_pair_kerning(previous, cp, size);
        const float advance = glyph_advance_for_codepoint(cp, size);
        if (line_width > 0.0f && line_width + kern + advance > max_width) {
            ++lines;
            line_width = 0.0f;
            previous = 0;
        } else {
            line_width += kern;
        }
        line_width += advance;
        previous = cp;
    }
    return lines;
}

static void draw_sdf_icon(float center_x, float center_y, float size, int icon_type, uint32_t color) {
    if (size <= 0.0f || screen_width <= 0 || screen_height <= 0) return;
    const float x = center_x - size * 0.5f;
    const float y = center_y - size * 0.5f;
    const GLfloat x0 = 2.0f * x / (float)screen_width - 1.0f;
    const GLfloat x1 = 2.0f * (x + size) / (float)screen_width - 1.0f;
    const GLfloat y0 = 1.0f - 2.0f * y / (float)screen_height;
    const GLfloat y1 = 1.0f - 2.0f * (y + size) / (float)screen_height;
    const GLfloat vertices[] = {x0,y0,0,0,1, x0,y1,0,1,1, x1,y1,1,1,1,
                                x0,y0,0,0,1, x1,y1,1,1,1, x1,y0,1,0,1};
    color = themed_color(color);
    const GLfloat rgba[] = {((color >> 16) & 255) / 255.0f, ((color >> 8) & 255) / 255.0f,
                            (color & 255) / 255.0f, ((color >> 24) & 255) / 255.0f};
    glUniform4fv(color_uniform, 1, rgba);
    glUniform1f(text_mode_uniform, 0.0f);
    glUniform1f(image_mode_uniform, 0.0f);
    glUniform1f(icon_mode_uniform, 1.0f);
    glUniform1f(icon_type_uniform, (float)icon_type);
    const GLsizei stride = 5 * (GLsizei)sizeof(GLfloat);
    glVertexAttribPointer((GLuint)position_attribute, 2, GL_FLOAT, GL_FALSE, stride, vertices);
    glVertexAttribPointer((GLuint)uv_attribute, 2, GL_FLOAT, GL_FALSE, stride, vertices + 2);
    glVertexAttribPointer((GLuint)coverage_attribute, 1, GL_FLOAT, GL_FALSE, stride, vertices + 4);
    glEnableVertexAttribArray((GLuint)position_attribute);
    glEnableVertexAttribArray((GLuint)uv_attribute);
    glEnableVertexAttribArray((GLuint)coverage_attribute);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glUniform1f(icon_mode_uniform, 0.0f);
}

static void draw_triangle(float top_x, float top_y, float left_x, float base_y,
                          float right_x, uint32_t color) {
    const GLfloat vertices[] = {
        2.0f * top_x / (float)screen_width - 1.0f, 1.0f - 2.0f * top_y / (float)screen_height, 0, 0, 1,
        2.0f * left_x / (float)screen_width - 1.0f, 1.0f - 2.0f * base_y / (float)screen_height, 0, 0, 1,
        2.0f * right_x / (float)screen_width - 1.0f, 1.0f - 2.0f * base_y / (float)screen_height, 0, 0, 1,
    };
    const GLfloat rgba[] = {((color >> 16) & 255) / 255.0f, ((color >> 8) & 255) / 255.0f,
                            (color & 255) / 255.0f, ((color >> 24) & 255) / 255.0f};
    glUniform4fv(color_uniform, 1, rgba);
    glUniform1f(text_mode_uniform, 0.0f); glUniform1f(image_mode_uniform, 0.0f);
    glUniform1f(icon_mode_uniform, 0.0f);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, font_texture);
    const GLsizei stride = 5 * (GLsizei)sizeof(GLfloat);
    glVertexAttribPointer((GLuint)position_attribute, 2, GL_FLOAT, GL_FALSE, stride, vertices);
    glVertexAttribPointer((GLuint)uv_attribute, 2, GL_FLOAT, GL_FALSE, stride, vertices + 2);
    glVertexAttribPointer((GLuint)coverage_attribute, 1, GL_FLOAT, GL_FALSE, stride, vertices + 4);
    glEnableVertexAttribArray((GLuint)position_attribute); glEnableVertexAttribArray((GLuint)uv_attribute);
    glEnableVertexAttribArray((GLuint)coverage_attribute);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

static void render_new_year_scene(float width, float height, float scale) {
    const float logical_width = width / scale;
    const float logical_height = height / scale;
    const uint64_t elapsed = monotonic_milliseconds() - new_year_start_ms;
    glClearColor(0.025f, 0.055f, 0.105f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glUniform1f(text_mode_uniform, 0.0f); glUniform1f(image_mode_uniform, 0.0f);
    glUniform1f(icon_mode_uniform, 0.0f);

    if (new_year_draw_tree) {
        const float x = (float)new_year_tree_x * scale;
        const float y = (float)new_year_tree_y * scale;
        const float tree_width = (float)new_year_tree_width * scale;
        const float tree_height = (float)new_year_tree_height * scale;
        const float center = x + tree_width * 0.5f;
        const int tiers = new_year_tree_tiers < 1 ? 1 : (new_year_tree_tiers > 12 ? 12 : new_year_tree_tiers);
        for (int tier = 0; tier < tiers; ++tier) {
            const float top = y + tree_height * ((float)tier / (float)tiers) * 0.58f;
            const float base = y + tree_height * (float)(tier + 1) / (float)tiers;
            const float tier_width = tree_width * (0.44f + 0.56f * (float)(tier + 1) / (float)tiers);
            draw_triangle(center, top, center - tier_width * 0.5f, base,
                          center + tier_width * 0.5f, tier % 2 == 0 ? 0xff167447u : 0xff0e6840u);
            if (new_year_branch_snow && tier < tiers - 1) {
                const float snow_width = tier_width * 0.72f;
                rounded_rectangle(center - snow_width * 0.5f, base - 3.0f * scale,
                                  snow_width, 6.0f * scale, 3.0f * scale, 0xffeaf6ffu);
            }
        }
        rounded_rectangle(center - tree_width * 0.075f, y + tree_height * 0.86f,
                          tree_width * 0.15f, tree_height * 0.14f, 4.0f * scale, 0xff80502du);
        if (new_year_star) draw_sdf_icon(center, y - 5.0f * scale, 28.0f * scale, CGUI_ICON_SUN, 0xffffd45eu);
        for (int light = 0; light < new_year_light_count; ++light) {
            if (new_year_blink_lights && ((elapsed / 450u + (uint64_t)light) & 1u) != 0u) continue;
            const float t = (float)(light + 1) / (float)(new_year_light_count + 1);
            const float light_y = y + tree_height * (0.18f + 0.64f * t);
            const float half_width = tree_width * (0.14f + 0.31f * t);
            const uint32_t colors[] = {0xffff5168u, 0xffffd45eu, 0xff73e4ffu, 0xfffff2d0u};
            const float zig = ((float)((light * 37) % 101) / 100.0f) * 2.0f - 1.0f;
            const float diameter = 8.0f * scale;
            rounded_rectangle(center + zig * half_width - diameter * 0.5f, light_y - diameter * 0.5f,
                              diameter, diameter, diameter * 0.5f, colors[light % 4]);
        }
    }

    if (new_year_draw_snow && new_year_snow_count > 0) {
        const int count = new_year_snow_count > 1500 ? 1500 : new_year_snow_count;
        const float seconds = (float)elapsed / 1000.0f;
        for (int i = 0; i < count; ++i) {
            const float phase = (float)((i * 73 + 19) % 997) / 997.0f;
            const float x_phase = (float)((i * 193 + 41) % 991) / 991.0f;
            const float logical_y = fmodf(phase * logical_height + seconds * (float)new_year_snow_speed, logical_height);
            const float sway = sinf(seconds * 0.8f + (float)i * 1.7f) * 13.0f;
            const float size = (3.0f + (float)(i % 4)) * scale;
            rounded_rectangle(fmodf(x_phase * logical_width + sway + logical_width, logical_width) * scale,
                              logical_y * scale, size, size, size * 0.5f, 0xffedf6ffu);
        }
    }
}

static void draw_top_bar(float scale, float width) {
    rectangle(0.0f, 0.0f, width, 64.0f * scale, 0xfff3edf7);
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
        const char *icon = item == 0 ? "•" : (item == 1 ? "···" : "i");
        const char *label = item == 0 ? "Каталог" : (item == 1 ? "Журнал" : "О проекте");
        draw_centered_text(icon, center, top + 25.0f * scale, 13.0f * scale, 44.0f * scale, ink);
        draw_centered_text(label, center, top + 50.0f * scale, 10.0f * scale, item_width - 4.0f * scale, ink);
    }
}

static void draw_fab(float scale, float width, float height) {
    const float nav_top = height - 64.0f * scale;
    const float size = 56.0f * scale;
    const float x = width - 20.0f * scale - size;
    const float y = nav_top - 68.0f * scale;
    rounded_rectangle(x, y, size, size, 16.0f * scale, 0xffeaddff);
    draw_sdf_icon(x + size * 0.5f, y + size * 0.5f, 24.0f * scale, CGUI_ICON_CHEVRON_RIGHT, 0xff21005d);
}

static void draw_filter_chips(float x, float y, float scale, float max_width) {
    static const char *labels[] = {"Все", "Игры", "Медиа"};
    static const float widths[] = {52.0f, 64.0f, 74.0f};
    float cursor = x;
    for (int i = 0; i < 3; ++i) {
        const float chip_width = widths[i] * scale;
        if (cursor + chip_width > x + max_width) break;
        const float chip_height = 40.0f * scale;
        if (i == ui_filter) {
            rounded_rectangle(cursor, y, chip_width, chip_height, 20.0f * scale, 0xffe8def8u);
        } else {
            rounded_rectangle(cursor, y, chip_width, chip_height, 20.0f * scale, 0xff79747eu);
            rounded_rectangle(cursor + scale, y + scale, chip_width - 2.0f * scale, chip_height - 2.0f * scale,
                              19.0f * scale, 0xfffef7ffu);
        }
        draw_centered_text(labels[i], cursor + chip_width * 0.5f, y + 25.0f * scale,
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
        if (description == NULL) {
            rounded_rectangle(x, row_y, width, row_height, 16.0f * scale, 0xffe8def8);
            const float label_size = 15.0f * scale;
            const float baseline = row_y + row_height * 0.5f + label_size * NATIVE_TEXT_SCALE * 0.308f;
            draw_centered_text(line, x + width * 0.5f, baseline, label_size, width - 28.0f * scale, 0xff1d192b);
        } else {
            rounded_rectangle(x, row_y, width, row_height, 16.0f * scale, 0xffece6f0);
            rounded_rectangle(x + 10.0f * scale, row_y + (row_height - 40.0f * scale) * 0.5f,
                              40.0f * scale, 40.0f * scale, 14.0f * scale, 0xffeaddff);
            draw_centered_text("", x + 30.0f * scale,
                               row_y + row_height * 0.5f + 5.0f * scale, 17.0f * scale,
                               36.0f * scale, 0xff6750a4);
            text_line(line, x + 62.0f * scale, row_y + 10.0f * scale,
                      15.0f * scale, width - 106.0f * scale, 0xff1d1b20);
            text_line(description, x + 62.0f * scale, row_y + 35.0f * scale, 10.0f * scale,
                      width - 108.0f * scale, 0xff625b71);
            draw_sdf_icon(x + width - 20.0f * scale,
                          row_y + row_height * 0.5f, 20.0f * scale,
                          CGUI_ICON_CHEVRON_RIGHT, 0xff6750a4);
        }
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
    float height = 2.0f * inset + (float)lines * text_size * NATIVE_TEXT_SCALE * 1.42f;
    if (height < 76.0f * scale) height = 76.0f * scale;
    if (height > max_height) height = max_height;
    rounded_rectangle(x, y, width, height, 16.0f * scale, 0xffece6f0);
    if (output != NULL && *output != 0)
        text_line(output, x + inset, y + inset, text_size, text_width, 0xff1d1b20);
    return height;
}

static void gradient_round_rect(float x, float y, float width, float height, float radius,
                                uint32_t left_color, uint32_t right_color) {
    if (width <= 0.0f || height <= 0.0f) return;
    if (radius > height * 0.5f) radius = height * 0.5f;
    enum { STRIPS = 96 };
    const float strip_width = width / (float)STRIPS;
    for (int i = 0; i < STRIPS; ++i) {
        const float strip_x = x + (float)i * strip_width;
        const float edge_distance = fminf(strip_x + strip_width * 0.5f - x,
                                           x + width - (strip_x + strip_width * 0.5f));
        float inset_y = 0.0f;
        if (edge_distance < radius) {
            const float dx = radius - edge_distance;
            inset_y = radius - sqrtf(fmaxf(0.0f, radius * radius - dx * dx));
        }
        rectangle(strip_x, y + inset_y, strip_width + 0.5f, height - inset_y * 2.0f,
                  blend_rgb(left_color, right_color, (float)i / (float)(STRIPS - 1)));
    }
}

static void draw_mod_action(const char *label, float x, float y, float width, float height,
                            float scale, int primary) {
    const float radius = 16.0f * scale;
    if (primary) {
        gradient_round_rect(x, y, width, height, radius, 0xffa93bd0u, 0xffdf69b8u);
        const float size = 16.0f * scale;
        const float baseline = y + height * 0.5f + size * NATIVE_TEXT_SCALE * 0.308f;
        draw_centered_text(label, x + width * 0.5f, baseline, size, width - 28.0f * scale, 0xfffdf8ffu);
    } else {
        rounded_rectangle(x, y, width, height, radius, 0xff79747e);
        rounded_rectangle(x + scale, y + scale, width - 2.0f * scale, height - 2.0f * scale,
                          radius - scale, 0xffece6f0);
        const float size = 15.0f * scale;
        const float baseline = y + height * 0.5f + size * NATIVE_TEXT_SCALE * 0.308f;
        draw_centered_text(label, x + width * 0.5f, baseline, size, width - 32.0f * scale, 0xff1d1b20);
    }
}

static void render_cplus_portrait(const char *titles, const char *output, float scale) {
    const float width = (float)screen_width;
    const float height = (float)screen_height;
    const float pad = 16.0f * scale;
    const float scroll = ui_scroll_y * scale;
    const float nav_top = height - 64.0f * scale;
    draw_top_bar(scale, width);
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, screen_width, screen_height);
    text_line(ui_tab == 0 ? (ui_controls_mode ? "Действия программы" : "Каталог проектов") :
              (ui_tab == 1 ? "Журнал выполнения" : "О приложении"),
              pad, 78.0f * scale - scroll, 23.0f * scale, width - pad * 2.0f, 0xff1d1b20u);
    if (ui_tab == 0) {
        float rows_y = (ui_controls_mode ? 142.0f : 174.0f) * scale - scroll;
        if (!ui_controls_mode) {
            draw_filter_chips(pad, 126.0f * scale - scroll, scale, width - pad * 2.0f);
        }
        const unsigned total = count_lines(titles);
        const unsigned limit = total < 12u ? total : 12u;
        draw_project_rows(titles, pad, rows_y, width - pad * 2.0f, scale, limit,
                          68.0f * scale, 60.0f * scale);
        float content_y = rows_y + (float)visible_item_count * 68.0f * scale + 18.0f * scale;
        if (visible_item_count > 0) {
            text_line("ВЫВОД ПРОГРАММЫ", pad, content_y, 10.0f * scale,
                      width - pad * 2.0f, 0xff625b71u);
            const char *visible_output = output != NULL && *output != 0 ? output : "Каталог main.cp. Выбери программу.";
            content_y += 18.0f * scale;
            const float output_height = draw_output_card(visible_output, pad, content_y,
                                                          width - pad * 2.0f, scale,
                                                          fmaxf(76.0f * scale, nav_top - content_y - 96.0f * scale));
            content_y += output_height + 16.0f * scale;
        }
        draw_mod_action("Журнал выполнения", pad, content_y, width - pad * 2.0f, 58.0f * scale, scale, 0);
        draw_mod_action("О приложении", pad, content_y + 70.0f * scale,
                        width - pad * 2.0f, 58.0f * scale, scale, 0);
        if (!ui_controls_mode && ui_filter == 0 && visible_item_count > 0)
            draw_fab(scale, width, height);
    } else {
        const char *visible_output = output != NULL && *output != 0 ? output : "Пока нет записей.";
        (void)draw_output_card(visible_output, pad, 142.0f * scale - scroll,
                               width - pad * 2.0f, scale, height - 230.0f * scale);
        draw_mod_action("← Назад к проектам", pad, height - 180.0f * scale,
                        width - pad * 2.0f, 58.0f * scale, scale, 0);
    }
    glDisable(GL_SCISSOR_TEST);
    if (game_image_count > 0) render_images(scale);
}

static void render_landscape(const char *titles, const char *output, float scale) {
    const float width = (float)screen_width;
    const float height = (float)screen_height;
    const float logical_height = height / scale;
    const float pad = 16.0f * scale;
    const float nav_top = height - 64.0f * scale;
    const float left_width = width * 0.47f;
    const float right_x = width * 0.51f;
    const float right_width = width - right_x - pad;
    draw_top_bar(scale, width);

    const char *left_title = ui_tab == 0 ? (ui_controls_mode ? "Действия" : "Каталог проектов") :
                             (ui_tab == 1 ? "Журнал" : "О проекте");
    text_line(left_title, pad, 80.0f * scale, 22.0f * scale, left_width - pad * 2.0f, 0xff1d1b20);

    if (ui_tab == 0 && !ui_controls_mode) draw_filter_chips(pad, 126.0f * scale, scale, left_width - pad * 2.0f);
    const float logical_row_y = ui_controls_mode ? 142.0f : 174.0f;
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
        rounded_rectangle(pad, row_y, left_width - pad * 2.0f, 82.0f * scale, 16.0f * scale,
                          ui_tab == 1 ? 0xffe8def8 : 0xffeaddff);
        text_line(ui_tab == 1 ? "Журнал" : "Змейка", pad + 16.0f * scale, row_y + 16.0f * scale,
                  17.0f * scale, left_width - pad * 2.0f - 32.0f * scale, 0xff21005d);
        text_line(ui_tab == 1 ? "Текущий результат программы" : "Нативный Material 3 UI",
                  pad + 16.0f * scale, row_y + 47.0f * scale, 11.0f * scale,
                  left_width - pad * 2.0f - 32.0f * scale, 0xff49454f);
        if (ui_tab == 2) {
            text_line("Проекты запускаются через общий runtime.", pad, row_y + 105.0f * scale,
                      12.0f * scale, left_width - pad * 2.0f, 0xff49454f);
            text_line("Каталог управляется файлом main.cp.", pad, row_y + 132.0f * scale,
                      12.0f * scale, left_width - pad * 2.0f, 0xff49454f);
        }
    }

    const char *right_title = ui_tab == 0 ? "ВЫВОД" : (ui_tab == 1 ? "ПОСЛЕДНИЙ ВЫВОД" : "О ПРИЛОЖЕНИИ");
    text_line(right_title, right_x, 80.0f * scale, 12.0f * scale, right_width, 0xff625b71);
    const float hero_y = 104.0f * scale;
    const float hero_height = ui_tab == 0 && !ui_controls_mode ? 80.0f * scale : 60.0f * scale;
    rounded_rectangle(right_x, hero_y, right_width, hero_height, 16.0f * scale,
                      ui_tab == 2 ? 0xffeaddff : 0xffe8def8);
    const char *hero_title = ui_tab == 2 ? "Playground" : (ui_controls_mode ? "Программа запущена" : "Привет! Выбирай проект");
    const char *hero_subtitle = ui_tab == 2 ? "Android · OpenGL ES" :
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
        const char *visible_output = output != NULL && *output != 0 ? output : "Каталог main.cp. Выбери программу.";
        float remaining = nav_top - output_y - 12.0f * scale;
        if (remaining > 0.0f) (void)draw_output_card(visible_output, right_x, output_y, right_width, scale, remaining);
    } else {
        rounded_rectangle(right_x, output_y, right_width, 74.0f * scale, 16.0f * scale, 0xfff3edf7);
        draw_centered_text("NATIVE RUNTIME", right_x + right_width * 0.5f,
                           output_y + 42.0f * scale, 13.0f * scale, right_width - 24.0f * scale, 0xff6750a4);
    }

    if (ui_tab == 0 && !ui_controls_mode && ui_filter == 0 && visible_item_count > 0) draw_fab(scale, width, height);
    render_images(scale);
    (void)logical_height;
}

static void render_portrait(const char *titles, const char *output, float scale) {
    const float width = (float)screen_width;
    const float height = (float)screen_height;
    const float pad = 16.0f * scale;
    const float nav_top = height - 64.0f * scale;
    draw_top_bar(scale, width);
    text_line(ui_tab == 0 ? (ui_controls_mode ? "Действия программы" : "Каталог проектов") :
              (ui_tab == 1 ? "Журнал" : "О проекте"), pad, 78.0f * scale, 23.0f * scale,
              width - pad * 2.0f, 0xff1d1b20);
    text_line(ui_tab == 0 ? "Проекты из корневого main.cp" :
              (ui_tab == 1 ? "Последний запуск и вывод" : "Android · Playground"),
              pad, 110.0f * scale, 12.0f * scale, width - pad * 2.0f, 0xff49454f);

    float content_y = 136.0f * scale;
    if (ui_tab == 0) {
        rounded_rectangle(pad, content_y, width - 2.0f * pad, 78.0f * scale, 16.0f * scale, 0xffeaddff);
        text_line("Playground", pad + 16.0f * scale, content_y + 14.0f * scale,
                  18.0f * scale, width - 2.0f * pad - 32.0f * scale, 0xff21005d);
        text_line("Material 3 · нативный интерфейс", pad + 16.0f * scale, content_y + 45.0f * scale,
                  11.0f * scale, width - 2.0f * pad - 32.0f * scale, 0xff49454f);
        content_y += 96.0f * scale;
        text_line(ui_controls_mode ? "ДЕЙСТВИЯ" : "ТВОИ ПРОЕКТЫ", pad, content_y, 10.0f * scale,
                  width - 2.0f * pad, 0xff6750a4);
        content_y += 18.0f * scale;
        if (!ui_controls_mode) {
            draw_filter_chips(pad, content_y, scale, width - 2.0f * pad);
            content_y += 48.0f * scale;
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
        rounded_rectangle(pad, content_y, width - 2.0f * pad, 82.0f * scale, 16.0f * scale,
                          ui_tab == 1 ? 0xffe8def8 : 0xffeaddff);
        text_line(ui_tab == 1 ? "Журнал выполнения" : "О приложении",
                  pad + 16.0f * scale, content_y + 16.0f * scale, 17.0f * scale,
                  width - 2.0f * pad - 32.0f * scale, 0xff21005d);
        text_line(ui_tab == 1 ? "Последний результат" : "Android · Material 3",
                  pad + 16.0f * scale, content_y + 47.0f * scale, 11.0f * scale,
                  width - 2.0f * pad - 32.0f * scale, 0xff49454f);
        content_y += 98.0f * scale;
    }

    if (ui_tab != 2) {
        text_line(ui_tab == 0 ? "ВЫВОД" : "ПОСЛЕДНИЙ ВЫВОД", pad, content_y,
                  10.0f * scale, width - 2.0f * pad, 0xff625b71);
        content_y += 18.0f * scale;
        const char *visible_output = output != NULL && *output != 0 ? output : "Выбери проект, чтобы увидеть результат.";
        const float remaining = nav_top - content_y - 10.0f * scale;
        if (remaining > 0.0f) (void)draw_output_card(visible_output, pad, content_y, width - 2.0f * pad, scale, remaining);
    } else {
        rounded_rectangle(pad, content_y, width - 2.0f * pad, 76.0f * scale, 16.0f * scale, 0xfff3edf7);
        text_line("Проекты загружаются из main.cp.", pad + 16.0f * scale,
                  content_y + 19.0f * scale, 12.0f * scale, width - 2.0f * pad - 32.0f * scale, 0xff49454f);
        text_line("Все экраны нарисованы в C / GLES.", pad + 16.0f * scale,
                  content_y + 44.0f * scale, 11.0f * scale, width - 2.0f * pad - 32.0f * scale, 0xff49454f);
    }
    if (ui_tab == 0 && !ui_controls_mode && ui_filter == 0 && visible_item_count > 0) draw_fab(scale, width, height);
    draw_bottom_navigation(scale, width, height);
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
    const float scale = display_density > 0.0f ? display_density : 1.0f;
    if (snake_mode) {
        render_snake((float)width, (float)height, scale);
        pthread_mutex_unlock(&state_mutex);
        return;
    }
    if (scene3d_enabled) {
        render_scene3d((float)width, (float)height, scale);
        pthread_mutex_unlock(&state_mutex);
        return;
    }
    if (new_year_enabled && (new_year_draw_tree || new_year_draw_snow)) {
        render_new_year_scene((float)width, (float)height, scale);
        pthread_mutex_unlock(&state_mutex);
        return;
    }
    const char *titles = menu_titles != NULL ? menu_titles : "";
    const char *output = program_output != NULL ? program_output : "";
    if (width > height * 1.1f) {
        render_landscape(titles, output, scale);
    } else if (ui_tab >= 0 && ui_tab <= 2) {
        render_cplus_portrait(titles, output, scale);
    } else {
        render_portrait(titles, output, scale);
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
    const float scale = display_density > 0.0f ? display_density : 1.0f;
    pthread_mutex_lock(&state_mutex);
    const int tab = ui_tab;
    const int controls = ui_controls_mode;
    const int filter = ui_filter;
    const unsigned count = visible_item_count;
    const float scroll = ui_scroll_y;
    unsigned entry_indices[12];
    memcpy(entry_indices, visible_entry_indices, sizeof(entry_indices));
    pthread_mutex_unlock(&state_mutex);

    const float nav_top = (float)height - 64.0f * scale;
    if (tab >= 0 && tab <= 2 && !landscape) {
        const float logical_height = (float)height / scale;
        const float lx = x / scale;
        const float ly = y / scale + scroll;
        const float page_x = 18.0f;
        const float screen_y = y / scale;
        if (tab != 0) return screen_y >= logical_height - 190.0f ? 100 : -1;
        if (!controls) {
            const float chip_widths[] = {52.0f, 64.0f, 74.0f};
            if (ly >= 126.0f && ly <= 166.0f && lx >= page_x) {
                float cursor = page_x;
                for (int item = 0; item < 3; ++item) {
                    const float next = cursor + chip_widths[item];
                    if (lx >= cursor && lx <= next) return 300 + item;
                    cursor = next + 8.0f;
                }
            }
        }
        const float rows_y = controls ? 142.0f : 174.0f;
        const float row_step = 68.0f;
        const float row_height = 60.0f;
        if (ly >= rows_y && ly < rows_y + (float)count * row_step) {
            const unsigned index = (unsigned)((ly - rows_y) / row_step);
            if (index < count && index < 12 && (ly - rows_y) - (float)index * row_step <= row_height)
                return (int)entry_indices[index];
        }
        if (!controls && filter == 0 && count > 0 && lx >= (float)width / scale - 82.0f &&
            screen_y >= logical_height - 132.0f) return 200;
        const float after_rows = rows_y + (float)count * row_step + 18.0f;
        const float utilities_y = after_rows + (count > 0 ? 110.0f : 0.0f);
        if (ly >= utilities_y && ly <= utilities_y + 58.0f) return 101;
        if (ly >= utilities_y + 70.0f && ly <= utilities_y + 128.0f) return 102;
        return -1;
    }
    if (!landscape && y >= nav_top) {
        int item = (int)(x / ((float)width / 3.0f));
        if (item < 0) item = 0;
        if (item > 2) item = 2;
        return 100 + item;
    }
        if (!landscape && y <= 48.0f * scale && x >= (float)width - 110.0f * scale &&
        x <= (float)width - 60.0f * scale) return 102;
    if (tab == 0 && !controls && filter == 0 && count > 0 && x >= (float)width - 82.0f * scale &&
        y >= nav_top - 68.0f * scale) return 200;
    if (tab != 0 || x > (landscape ? (float)width * 0.49f : (float)width)) return -1;

    if (!controls) {
        const float chip_y = (landscape ? 126.0f : 250.0f) * scale;
        const float chip_x = (landscape ? 22.0f : 18.0f) * scale;
        const float chip_widths[] = {52.0f, 64.0f, 74.0f};
        if (y >= chip_y && y <= chip_y + 40.0f * scale) {
            float cursor = chip_x;
            for (int item = 0; item < 3; ++item) {
                const float next = cursor + chip_widths[item] * scale;
                if (x >= cursor && x <= next) return 300 + item;
                cursor = next + 8.0f * scale;
            }
        }
    }

    const float row_top = landscape ? (controls ? 142.0f : 174.0f) * scale
                                    : (controls ? 250.0f : 298.0f) * scale;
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
