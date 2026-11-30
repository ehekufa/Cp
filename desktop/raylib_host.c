#include "raylib.h"
#include "raymath.h"
#include "ran.h"
#include "cgui.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BOXES 1024
#define MAX_PIXEL_RECTS 8192
#define MAX_BUTTONS 32
#define MAX_LABEL 160
#define MAX_JOYSTICKS 8
#define MAX_SOUND_CACHE 16
#define MAX_QUEUED_SOUNDS 16
#define MAX_ASSET_PATH 512

typedef struct { int x, y, z, w, h, d; unsigned color; } Box;
typedef struct { int x, y, w, h; unsigned color; } PixelRect;
typedef struct { char id[96], label[MAX_LABEL]; } Button;
typedef struct { char id[96]; int x, y, size; } Joystick;
typedef struct { char path[MAX_ASSET_PATH]; Sound sound; int loaded; } CachedSound;

static Box boxes[MAX_BOXES];
static int box_count, grid_w, grid_h, grid_d;
static PixelRect pixel_rects[MAX_PIXEL_RECTS];
static int pixel_rect_count;
static int camera_enabled, camera_x, camera_y, camera_z, camera_yaw;
static Button buttons[MAX_BUTTONS];
static int button_count;
static Joystick joysticks[MAX_JOYSTICKS];
static int joystick_count;
static char status_text[2048];
static char source_dir[MAX_ASSET_PATH];

static int audio_ready = 0;
static CachedSound sound_cache[MAX_SOUND_CACHE];
static int sound_cache_count = 0;
static Music active_music;
static int music_loaded = 0;
static char active_music_path[MAX_ASSET_PATH];
static char queued_sounds[MAX_QUEUED_SOUNDS][MAX_ASSET_PATH];
static int queued_sound_count = 0;
static char pending_music_path[MAX_ASSET_PATH];
static int pending_music_stop = 0;

static CguiWidget *overlay_root;
typedef struct { int screen_width, screen_height; float row_x, button_y; char clicked_id[96]; } OverlayRendererState;
static OverlayRendererState overlay_state;
static void overlay_rebuild(void);

static char *next_field(char **cursor, char separator) {
    if (!cursor || !*cursor) return NULL;
    char *field = *cursor;
    char *end = strchr(field, separator);
    if (end) { *end = 0; *cursor = end + 1; }
    else *cursor = NULL;
    return field;
}

static char *hex_decode(const char *text, char *out, size_t cap) {
    size_t n = strlen(text);
    if ((n & 1u) || n / 2 >= cap) { out[0] = 0; return out; }
    for (size_t i = 0; i < n / 2; ++i) {
        unsigned v = 0;
        if (sscanf(text + i * 2, "%2x", &v) != 1) { out[0] = 0; return out; }
        out[i] = (char)v;
    }
    out[n / 2] = 0;
    return out;
}

static void encode_hex(const char *text, char *out, size_t capacity) {
    static const char digits[] = "0123456789abcdef";
    size_t n = strlen(text);
    if (capacity < n * 2 + 1) { out[0] = 0; return; }
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)text[i];
        out[i * 2] = digits[c >> 4];
        out[i * 2 + 1] = digits[c & 15];
    }
    out[n * 2] = 0;
}

static void extract_directory(const char *path, char *out, size_t cap) {
    const char *slash = strrchr(path, '/');
    const char *backslash = strrchr(path, '\\');
    const char *sep = slash;
    if (backslash && (!sep || backslash > sep)) sep = backslash;
    if (!sep) {
        snprintf(out, cap, ".");
        return;
    }
    size_t len = (size_t)(sep - path);
    if (len == 0) {
        snprintf(out, cap, "/");
        return;
    }
    if (len >= cap) len = cap - 1;
    memcpy(out, path, len);
    out[len] = 0;
}

static int resolve_asset_path(const char *rel, char *out, size_t cap) {
    if (!rel || !*rel) return 0;
    if (FileExists(rel)) {
        snprintf(out, cap, "%s", rel);
        return 1;
    }
    if (*source_dir) {
        snprintf(out, cap, "%s/%s", source_dir, rel);
        if (FileExists(out)) return 1;
        snprintf(out, cap, "%s/../%s", source_dir, rel);
        if (FileExists(out)) return 1;
    }
    return 0;
}

static void audio_play_sound(const char *rel_path) {
    if (!audio_ready) return;
    char resolved[MAX_ASSET_PATH];
    if (!resolve_asset_path(rel_path, resolved, sizeof(resolved))) return;
    for (int i = 0; i < sound_cache_count; ++i) {
        if (strcmp(sound_cache[i].path, resolved) == 0 && sound_cache[i].loaded) {
            PlaySound(sound_cache[i].sound);
            return;
        }
    }
    if (sound_cache_count >= MAX_SOUND_CACHE) return;
    Sound s = LoadSound(resolved);
    if (s.frameCount > 0) {
        CachedSound *slot = &sound_cache[sound_cache_count++];
        snprintf(slot->path, sizeof(slot->path), "%s", resolved);
        slot->sound = s;
        slot->loaded = 1;
        PlaySound(slot->sound);
    }
}

static void audio_stop_music(void) {
    if (music_loaded) {
        StopMusicStream(active_music);
        UnloadMusicStream(active_music);
        music_loaded = 0;
        active_music_path[0] = 0;
    }
}

static void audio_play_music(const char *rel_path) {
    if (!audio_ready) return;
    char resolved[MAX_ASSET_PATH];
    if (!resolve_asset_path(rel_path, resolved, sizeof(resolved))) return;
    if (music_loaded && strcmp(active_music_path, resolved) == 0) {
        if (!IsMusicStreamPlaying(active_music)) PlayMusicStream(active_music);
        return;
    }
    audio_stop_music();
    Music m = LoadMusicStream(resolved);
    if (m.frameCount > 0) {
        active_music = m;
        active_music.looping = true;
        music_loaded = 1;
        snprintf(active_music_path, sizeof(active_music_path), "%s", resolved);
        PlayMusicStream(active_music);
    }
}

static void audio_flush_commands(void) {
    if (!audio_ready) {
        queued_sound_count = 0;
        pending_music_path[0] = 0;
        pending_music_stop = 0;
        return;
    }
    for (int i = 0; i < queued_sound_count; ++i) {
        audio_play_sound(queued_sounds[i]);
    }
    queued_sound_count = 0;
    if (pending_music_stop) {
        audio_stop_music();
        pending_music_stop = 0;
    }
    if (*pending_music_path) {
        audio_play_music(pending_music_path);
        pending_music_path[0] = 0;
    }
}

static void audio_shutdown(void) {
    audio_stop_music();
    for (int i = 0; i < sound_cache_count; ++i) {
        if (sound_cache[i].loaded) UnloadSound(sound_cache[i].sound);
    }
    sound_cache_count = 0;
    if (audio_ready) {
        CloseAudioDevice();
        audio_ready = 0;
    }
}

static int has_button_id(const char *id) {
    for (int i = 0; i < button_count; ++i) {
        if (strcmp(buttons[i].id, id) == 0) return 1;
    }
    return 0;
}

static int find_joystick_index(const char *id) {
    for (int i = 0; i < joystick_count; ++i) {
        if (strcmp(joysticks[i].id, id) == 0) return i;
    }
    return -1;
}

static int execute(const char *source, const char *event) {
    char *result = ran_run_source_with_event(source, event);
    if (!result) {
        snprintf(status_text, sizeof(status_text), "Ran runtime returned no result");
        return 0;
    }
    box_count = pixel_rect_count = button_count = joystick_count = 0;
    grid_w = grid_h = grid_d = 0;
    camera_enabled = 0;
    status_text[0] = 0;
    queued_sound_count = 0;
    pending_music_path[0] = 0;
    pending_music_stop = 0;

    char *lines = result;
    for (char *line = next_field(&lines, '\n'); line; line = next_field(&lines, '\n')) {
        if ((unsigned char)line[0] == 0x1e) {
            char *fields[9] = {0};
            int count = 0;
            char *columns = line;
            for (char *part = next_field(&columns, '\t'); part && count < 9; part = next_field(&columns, '\t')) {
                fields[count++] = part;
            }
            if (count == 4 && !strcmp(fields[0] + 1, "SCENE3D")) {
                grid_w = atoi(fields[1]); grid_h = atoi(fields[2]); grid_d = atoi(fields[3]);
            } else if (count == 5 && !strcmp(fields[0] + 1, "CAMERA3D")) {
                camera_enabled = 1;
                camera_x = atoi(fields[1]); camera_y = atoi(fields[2]);
                camera_z = atoi(fields[3]); camera_yaw = atoi(fields[4]);
            } else if (count == 8 && !strcmp(fields[0] + 1, "BOX3D") && box_count < MAX_BOXES) {
                Box *b = &boxes[box_count++];
                b->x = atoi(fields[1]); b->y = atoi(fields[2]); b->z = atoi(fields[3]);
                b->w = atoi(fields[4]); b->h = atoi(fields[5]); b->d = atoi(fields[6]);
                b->color = (unsigned)strtoul(fields[7], NULL, 16);
            } else if (count == 6 && !strcmp(fields[0] + 1, "PIXEL_RECT") && pixel_rect_count < MAX_PIXEL_RECTS) {
                PixelRect *r = &pixel_rects[pixel_rect_count++];
                r->x = atoi(fields[1]); r->y = atoi(fields[2]);
                r->w = atoi(fields[3]); r->h = atoi(fields[4]);
                r->color = (unsigned)strtoul(fields[5], NULL, 16);
            } else if (count == 5 && !strcmp(fields[0] + 1, "JOYSTICK") && joystick_count < MAX_JOYSTICKS) {
                Joystick *j = &joysticks[joystick_count++];
                j->x = atoi(fields[1]); j->y = atoi(fields[2]); j->size = atoi(fields[3]);
                hex_decode(fields[4], j->id, sizeof(j->id));
            } else if (count == 3 && !strcmp(fields[0] + 1, "BUTTON") && button_count < MAX_BUTTONS) {
                Button *b = &buttons[button_count++];
                hex_decode(fields[1], b->id, sizeof(b->id));
                hex_decode(fields[2], b->label, sizeof(b->label));
            } else if (count == 2 && !strcmp(fields[0] + 1, "LABEL")) {
                char label[MAX_LABEL];
                hex_decode(fields[1], label, sizeof(label));
                if (*label && strlen(status_text) + strlen(label) + 2 < sizeof(status_text)) {
                    if (*status_text) strcat(status_text, "  |  ");
                    strcat(status_text, label);
                }
            } else if (count == 2 && !strcmp(fields[0] + 1, "SOUND") && queued_sound_count < MAX_QUEUED_SOUNDS) {
                hex_decode(fields[1], queued_sounds[queued_sound_count], MAX_ASSET_PATH);
                if (*queued_sounds[queued_sound_count]) queued_sound_count++;
            } else if (count == 2 && !strcmp(fields[0] + 1, "MUSIC")) {
                hex_decode(fields[1], pending_music_path, sizeof(pending_music_path));
                pending_music_stop = 0;
            } else if (count == 1 && !strcmp(fields[0] + 1, "STOP_MUSIC")) {
                pending_music_stop = 1;
                pending_music_path[0] = 0;
            }
        } else if (*line && strlen(status_text) + strlen(line) + 4 < sizeof(status_text)) {
            if (*status_text) strcat(status_text, "  ");
            strcat(status_text, line);
        }
    }
    ran_free_string(result);
    audio_flush_commands();
    overlay_rebuild();
    return (grid_w > 0 && grid_h > 0 && grid_d > 0) || pixel_rect_count > 0;
}

static Color unpack_color(unsigned rgb) {
    return (Color){(unsigned char)(rgb >> 16), (unsigned char)(rgb >> 8), (unsigned char)rgb, 255};
}
static Color unpack_argb(uint32_t argb) {
    return (Color){(unsigned char)(argb >> 16), (unsigned char)(argb >> 8), (unsigned char)argb, (unsigned char)(argb >> 24)};
}

static void overlay_rebuild(void) {
    if (overlay_root) cgui_widget_destroy(overlay_root);
    overlay_root = cgui_window("raylib-overlay", "", 1.0f, 1.0f);
    if (!overlay_root) return;
    CguiStyle panel = {0xffeff4fb, 0xff0c0f17, 0xff8cf2bd, 17.0f, 10.0f, 8.0f};
    cgui_widget_set_style(overlay_root, &panel);
    CguiWidget *column = cgui_column(overlay_root, "overlay-content");
    const char *title = grid_w > 0
        ? (camera_enabled ? "Ran / Raylib 3D  ·  First-person camera" : "Ran / Raylib 3D  ·  Right-drag: orbit  ·  Wheel: zoom")
        : (pixel_rect_count > 0 ? "Ran / Raylib 2D  ·  WASD / Arrows: move  ·  Space / Enter: action  ·  R: reset"
                                : "Ran / Raylib");
    if (!column || !cgui_label(column, "overlay-title", title)) return;
    if (!cgui_label(column, "overlay-status", status_text)) return;
    CguiWidget *row = cgui_row(column, "game-actions");
    if (!row) return;
    for (int i = 0; i < button_count; ++i) {
        CguiWidget *button = cgui_button(row, buttons[i].id, buttons[i].label);
        if (!button) break;
        CguiStyle style = {0xffeff4fb, 0xff303c4f, 0xff8cf2bd, 17.0f, 9.0f, 10.0f};
        cgui_widget_set_style(button, &style);
    }
}

static void overlay_begin_frame(void *userdata, const CguiWidget *root) {
    (void)root;
    OverlayRendererState *state = (OverlayRendererState *)userdata;
    state->screen_width = GetScreenWidth();
    state->screen_height = GetScreenHeight();
    state->clicked_id[0] = 0;
}
static void overlay_begin_window(void *userdata, const CguiWidget *window) {
    (void)window; (void)userdata;
    DrawRectangle(0, 0, GetScreenWidth(), 88, (Color){12, 15, 23, 232});
}
static void overlay_begin_layout(void *userdata, const CguiWidget *layout) {
    OverlayRendererState *state = (OverlayRendererState *)userdata;
    if (cgui_widget_kind(layout) == CGUI_ROW) {
        state->row_x = 18.0f;
        state->button_y = (float)state->screen_height - 62.0f;
    }
}
static void overlay_end_layout(void *userdata) { (void)userdata; }
static void overlay_text(void *userdata, const CguiWidget *label) {
    (void)userdata;
    const char *id = cgui_widget_id(label);
    const char *text = cgui_widget_text(label);
    if (strcmp(id, "overlay-title") == 0) DrawText(text, 22, 16, 17, RAYWHITE);
    else DrawText(text, 22, 46, 16, (Color){190, 205, 226, 255});
}
static int overlay_button(void *userdata, const CguiWidget *widget) {
    OverlayRendererState *state = (OverlayRendererState *)userdata;
    const char *label = cgui_widget_text(widget);
    const char *id = cgui_widget_id(widget);
    const int compact = camera_enabled && (!strcmp(id, "fire") || !strcmp(id, "jump"));
    const int text_size = compact ? 14 : 17;
    const int width = compact ? (!strcmp(id, "fire") ? 54 : 60) : MeasureText(label, text_size) + 28;
    const float height = compact ? 34.0f : 42.0f;
    Rectangle bounds = {state->row_x, state->button_y, (float)width, height};
    const int hovered = CheckCollisionPointRec(GetMousePosition(), bounds);
    const CguiStyle *style = cgui_widget_style(widget);
    Color bg = unpack_argb(style ? style->background : 0xff303c4f);
    if (hovered) {
        bg.r = (unsigned char)(bg.r + 24 > 255 ? 255 : bg.r + 24);
        bg.g = (unsigned char)(bg.g + 24 > 255 ? 255 : bg.g + 24);
        bg.b = (unsigned char)(bg.b + 24 > 255 ? 255 : bg.b + 24);
    }
    DrawRectangleRounded(bounds, 0.22f, 8, bg);
    DrawText(label, (int)bounds.x + (compact ? 8 : 14), (int)bounds.y + (compact ? 10 : 12), text_size,
             unpack_argb(style ? style->foreground : 0xffeff4fb));
    state->row_x += (float)width + 8.0f;
    if (hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        snprintf(state->clicked_id, sizeof(state->clicked_id), "%s", cgui_widget_id(widget));
        return 1;
    }
    return 0;
}
static void overlay_end_window(void *userdata) { (void)userdata; }
static void overlay_background(void *userdata, uint32_t color) { (void)userdata; (void)color; }

static CguiRenderer overlay_renderer = {
    .userdata = &overlay_state,
    .begin_window = overlay_begin_window,
    .begin_layout = overlay_begin_layout,
    .end_layout = overlay_end_layout,
    .text = overlay_text,
    .button = overlay_button,
    .editor = NULL,
    .end_window = overlay_end_window,
    .begin_frame = overlay_begin_frame,
    .background = overlay_background,
    .image = NULL,
    .image_button = NULL,
    .end_frame = NULL
};

static int load_source_file(const char *path, char **out) {
    char *expanded = ran_load_project_source(path);
    if (expanded && strncmp(expanded, "Ошибка:", strlen("Ошибка:")) != 0) {
        size_t len = strlen(expanded);
        char *copy = (char *)malloc(len + 1);
        if (!copy) { ran_free_string(expanded); return 0; }
        memcpy(copy, expanded, len + 1);
        ran_free_string(expanded);
        *out = copy;
        return 1;
    }
    if (expanded) {
        fprintf(stderr, "%s\n", expanded);
        ran_free_string(expanded);
    }
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return 0; }
    long size = ftell(f);
    if (size < 0 || size > 16 * 1024 * 1024 || fseek(f, 0, SEEK_SET) != 0) { fclose(f); return 0; }
    char *data = (char *)malloc((size_t)size + 1);
    if (!data) { fclose(f); return 0; }
    size_t read = fread(data, 1, (size_t)size, f);
    fclose(f);
    if (read != (size_t)size) { free(data); return 0; }
    data[size] = 0;
    *out = data;
    return 1;
}

static int joystick_event_for_xy(const char *id, int x, int y, int active, char *event, size_t capacity) {
    char encoded[192];
    encode_hex(id, encoded, sizeof(encoded));
    return snprintf(event, capacity, "__ran_joy__:%s:%d:%d:%d", encoded, x, y, active ? 1 : 0) > 0;
}

static int joystick_event_for(const Joystick *j, Vector2 pointer, int active, char *event, size_t capacity) {
    float radius = (float)j->size * 0.5f;
    float cx = (float)GetScreenWidth() * j->x / 1000.0f;
    float cy = (float)GetScreenHeight() * j->y / 1000.0f;
    float dx = pointer.x - cx;
    float dy = pointer.y - cy;
    float distance = sqrtf(dx * dx + dy * dy);
    if (distance > radius && distance > 0) { dx *= radius / distance; dy *= radius / distance; }
    int x = active ? (int)lroundf(dx / radius * 100.0f) : 0;
    int y = active ? (int)lroundf(-dy / radius * 100.0f) : 0;
    return joystick_event_for_xy(j->id, x, y, active, event, capacity);
}

static void draw_pixel_canvas(void) {
    if (pixel_rect_count <= 0) return;
    int min_x = pixel_rects[0].x;
    int min_y = pixel_rects[0].y;
    int max_x = pixel_rects[0].x + pixel_rects[0].w;
    int max_y = pixel_rects[0].y + pixel_rects[0].h;
    for (int i = 1; i < pixel_rect_count; ++i) {
        if (pixel_rects[i].x < min_x) min_x = pixel_rects[i].x;
        if (pixel_rects[i].y < min_y) min_y = pixel_rects[i].y;
        if (pixel_rects[i].x + pixel_rects[i].w > max_x) max_x = pixel_rects[i].x + pixel_rects[i].w;
        if (pixel_rects[i].y + pixel_rects[i].h > max_y) max_y = pixel_rects[i].y + pixel_rects[i].h;
    }
    const float canvas_w = (float)(max_x - min_x > 0 ? max_x - min_x : 1);
    const float canvas_h = (float)(max_y - min_y > 0 ? max_y - min_y : 1);
    const float pad_x = 24.0f;
    const float top_margin = 98.0f;
    const float bottom_margin = 76.0f;
    const float avail_w = fmaxf(64.0f, (float)GetScreenWidth() - pad_x * 2.0f);
    const float avail_h = fmaxf(64.0f, (float)GetScreenHeight() - top_margin - bottom_margin);
    const float scale = fminf(avail_w / canvas_w, avail_h / canvas_h);
    const float draw_w = canvas_w * scale;
    const float draw_h = canvas_h * scale;
    const float origin_x = ((float)GetScreenWidth() - draw_w) * 0.5f;
    const float origin_y = top_margin + (avail_h - draw_h) * 0.5f;

    DrawRectangle((int)floorf(origin_x) - 3, (int)floorf(origin_y) - 3,
                  (int)ceilf(draw_w) + 6, (int)ceilf(draw_h) + 6, (Color){44, 62, 88, 255});
    for (int i = 0; i < pixel_rect_count; ++i) {
        const PixelRect *r = &pixel_rects[i];
        int rx = (int)floorf(origin_x + (float)(r->x - min_x) * scale);
        int ry = (int)floorf(origin_y + (float)(r->y - min_y) * scale);
        int rw = (int)ceilf((float)r->w * scale);
        int rh = (int)ceilf((float)r->h * scale);
        if (rw < 1) rw = 1;
        if (rh < 1) rh = 1;
        DrawRectangle(rx, ry, rw, rh, unpack_color(r->color));
    }
}

static const char *pick_primary_action_button(void) {
    static const char *preferred[] = {"play", "start", "dash", "jump", "fire", "retry", "restart", NULL};
    for (int i = 0; preferred[i]; ++i) {
        if (has_button_id(preferred[i])) return preferred[i];
    }
    return button_count > 0 ? buttons[0].id : NULL;
}

static const char *pick_reset_button(void) {
    static const char *preferred[] = {"restart", "reset", "retry", "menu", NULL};
    for (int i = 0; preferred[i]; ++i) {
        if (has_button_id(preferred[i])) return preferred[i];
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc != 2) { fprintf(stderr, "Usage: ran-raylib game.rn\n"); return 2; }
    extract_directory(argv[1], source_dir, sizeof(source_dir));
    char *source = NULL;
    if (!load_source_file(argv[1], &source)) {
        fprintf(stderr, "Cannot read source file (maximum 16 MiB).\n");
        return 1;
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1000, 760, "Ran · Raylib");
    SetTargetFPS(60);
    InitAudioDevice();
    audio_ready = IsAudioDeviceReady() ? 1 : 0;

    execute(source, NULL);

    Camera3D camera = {0};
    camera.position = (Vector3){14, 13, 17};
    camera.target = (Vector3){0, 0, 0};
    camera.up = (Vector3){0, 1, 0};
    camera.fovy = 45;
    camera.projection = CAMERA_PERSPECTIVE;

    float yaw = 0;
    double last_tick = GetTime();
    Vector2 previous = GetMousePosition();
    char previous_joy[256] = {0};
    int active_joy = -1;
    char previous_key_joy[256] = {0};

    while (!WindowShouldClose()) {
        if (music_loaded) UpdateMusicStream(active_music);

        if (grid_w > 0) {
            if (!camera_enabled && IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
                Vector2 m = GetMousePosition();
                yaw += (m.x - previous.x) * 0.008f;
                camera.position.x = camera.target.x + 20 * sinf(yaw);
                camera.position.z = camera.target.z + 20 * cosf(yaw);
                camera.position.y = 13 + (previous.y - m.y) * 0.04f;
            }
            if (camera_enabled) {
                float angle = (float)camera_yaw * DEG2RAD;
                camera.position = (Vector3){(float)(-grid_w / 2) + camera_x, (float)camera_y, (float)(-grid_d / 2) + camera_z};
                camera.target = (Vector3){camera.position.x + sinf(angle), camera.position.y, camera.position.z + cosf(angle)};
                camera.up = (Vector3){0, 1, 0};
                camera.fovy = 70.0f;
            }
            if (GetMouseWheelMove() != 0) {
                Vector3 delta = Vector3Subtract(camera.position, camera.target);
                camera.position = Vector3Add(camera.target, Vector3Scale(delta, GetMouseWheelMove() > 0 ? 0.9f : 1.1f));
            }
            if (IsKeyPressed(KEY_A)) execute(source, "x_minus");
            if (IsKeyPressed(KEY_D)) execute(source, "x_plus");
            if (IsKeyPressed(KEY_W)) execute(source, "z_minus");
            if (IsKeyPressed(KEY_S)) execute(source, "z_plus");
            if (IsKeyPressed(KEY_Q)) execute(source, "y_plus");
            if (IsKeyPressed(KEY_E)) execute(source, "y_minus");
            if (IsKeyPressed(KEY_SPACE) && has_button_id("jump")) execute(source, "jump");
            if (IsKeyPressed(KEY_F) && has_button_id("fire")) execute(source, "fire");
        } else {
            if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
                const char *action = pick_primary_action_button();
                if (action) execute(source, action);
            }
            if (IsKeyPressed(KEY_R)) {
                const char *reset_id = pick_reset_button();
                if (reset_id) execute(source, reset_id);
            }
            if (IsKeyPressed(KEY_M) && has_button_id("mute")) {
                execute(source, "mute");
            }
        }
        previous = GetMousePosition();

        int move_joy_idx = find_joystick_index("move");
        if (move_joy_idx >= 0 && active_joy != move_joy_idx) {
            int kx = 0, ky = 0;
            if (IsKeyDown(KEY_LEFT) || (grid_w == 0 && IsKeyDown(KEY_A))) kx -= 100;
            if (IsKeyDown(KEY_RIGHT) || (grid_w == 0 && IsKeyDown(KEY_D))) kx += 100;
            if (IsKeyDown(KEY_UP) || (grid_w == 0 && IsKeyDown(KEY_W))) ky += 100;
            if (IsKeyDown(KEY_DOWN) || (grid_w == 0 && IsKeyDown(KEY_S))) ky -= 100;
            char key_event[256] = {0};
            if (kx != 0 || ky != 0) {
                joystick_event_for_xy("move", kx, ky, 1, key_event, sizeof(key_event));
            }
            if (strcmp(key_event, previous_key_joy) != 0) {
                if (*key_event) {
                    execute(source, key_event);
                } else if (*previous_key_joy) {
                    char release[256];
                    joystick_event_for_xy("move", 0, 0, 0, release, sizeof(release));
                    execute(source, release);
                }
                snprintf(previous_key_joy, sizeof(previous_key_joy), "%s", key_event);
            }
        } else if (*previous_key_joy) {
            previous_key_joy[0] = 0;
        }

        const double tick_period = grid_w > 0 ? (camera_enabled ? 0.18 : 0.8) : 0.05;
        if ((grid_w > 0 || pixel_rect_count > 0) && GetTime() - last_tick >= tick_period) {
            execute(source, "__ran_tick");
            last_tick = GetTime();
        }

        if (joystick_count > 0) {
            Vector2 pointer = GetMousePosition();
            int found = -1;
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                for (int i = 0; i < joystick_count; i++) {
                    float cx = (float)GetScreenWidth() * joysticks[i].x / 1000.0f;
                    float cy = (float)GetScreenHeight() * joysticks[i].y / 1000.0f;
                    float dx = pointer.x - cx, dy = pointer.y - cy;
                    if (dx * dx + dy * dy <= (float)joysticks[i].size * joysticks[i].size * 0.36f) {
                        found = i;
                        break;
                    }
                }
            }
            char event[256] = {0};
            if (found >= 0) {
                active_joy = found;
                joystick_event_for(&joysticks[found], pointer, 1, event, sizeof(event));
            }
            if (strcmp(event, previous_joy) != 0) {
                if (*event) execute(source, event);
                else if (*previous_joy && active_joy >= 0 && active_joy < joystick_count) {
                    char release[256];
                    joystick_event_for(&joysticks[active_joy], (Vector2){0, 0}, 0, release, sizeof(release));
                    execute(source, release);
                    active_joy = -1;
                }
                snprintf(previous_joy, sizeof(previous_joy), "%s", event);
            }
        }

        BeginDrawing();
        ClearBackground((Color){14, 19, 30, 255});
        if (grid_w > 0) {
            BeginMode3D(camera);
            DrawGrid((grid_w > grid_d ? grid_w : grid_d) + 2, 1.0f);
            Vector3 origin = {(float)(-grid_w / 2), 0, (float)(-grid_d / 2)};
            DrawCubeWires((Vector3){origin.x + grid_w / 2.0f, grid_h / 2.0f, origin.z + grid_d / 2.0f},
                          (float)grid_w, (float)grid_h, (float)grid_d, (Color){75, 90, 115, 180});
            for (int i = 0; i < box_count; i++) {
                Box b = boxes[i];
                Vector3 p = {origin.x + b.x + b.w / 2.0f, b.y + b.h / 2.0f, origin.z + b.z + b.d / 2.0f};
                Color c = unpack_color(b.color);
                DrawCube(p, b.w, b.h, b.d, c);
                DrawCubeWires(p, b.w, b.h, b.d, (Color){235, 240, 255, 190});
            }
            EndMode3D();
        } else if (pixel_rect_count > 0) {
            draw_pixel_canvas();
        } else {
            DrawText("No 2D pixel_rect or 3D scene3d frame found", 32, 120, 24, WHITE);
        }

        for (int i = 0; i < joystick_count; i++) {
            Joystick j = joysticks[i];
            float r = j.size * 0.5f;
            Vector2 center = {(float)GetScreenWidth() * j.x / 1000.0f, (float)GetScreenHeight() * j.y / 1000.0f};
            DrawCircleV(center, r, (Color){55, 75, 105, 140});
            DrawCircleLines((int)center.x, (int)center.y, r, (Color){180, 205, 235, 210});
            Vector2 knob = center;
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                Vector2 m = GetMousePosition();
                float dx = m.x - center.x, dy = m.y - center.y, d = sqrtf(dx * dx + dy * dy);
                if (d < r * 1.2f) {
                    float limit = r * 0.55f;
                    if (d > limit && d > 0) { dx *= limit / d; dy *= limit / d; }
                    knob = (Vector2){center.x + dx, center.y + dy};
                }
            }
            DrawCircleV(knob, r * 0.34f, (Color){110, 185, 255, 235});
        }
        if (overlay_root) (void)cgui_render(overlay_root, &overlay_renderer);
        EndDrawing();

        if (*overlay_state.clicked_id) execute(source, overlay_state.clicked_id);
    }

    audio_shutdown();
    CloseWindow();
    if (overlay_root) cgui_widget_destroy(overlay_root);
    free(source);
    return 0;
}
