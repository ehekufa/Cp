// Raylib adapter only: the world, collision, pickups, restart and rules are Ran.
#include "raylib.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static const Color sky = { 9, 14, 29, 255 };
static const Color neon = { 75, 247, 205, 255 };
static const Color amber = { 255, 183, 80, 255 };
static const Color pink = { 252, 94, 147, 255 };
static int frame, test, headless, score, remaining, phase, saw_win;
static int audio, track, loaded[2];
static Music soundtrack[2];
static Vector3 player;

static int held(int a, int b) { return IsKeyDown(a) || IsKeyDown(b); }

#if defined(__ANDROID__)
static unsigned char *track_data[2];
static int touch_mask, last_touch_mask, first_frame, touch_count;

static Rectangle touch_button(int key) {
    float h = (float)GetScreenHeight(), w = (float)GetScreenWidth();
    float u = h / 10;
    const Vector2 positions[] = {{.3f, 2.2f}, {2.4f, 2.2f}, {1.35f, 3.25f}, {1.35f, 1.15f}};
    if (key == 4) return (Rectangle){w - 2.6f*u, h - 1.45f*u, 2.3f*u, u};
    return (Rectangle){positions[key].x*u, h - positions[key].y*u, u, u};
}

static void sample_touch(void) {
    last_touch_mask = touch_mask;
    touch_mask = 0;
    int count = GetTouchPointCount();
    if (count && !touch_count) {
        Vector2 point = GetTouchPosition(0);
        TraceLog(LOG_DEBUG, "NEON_VAULT: touch x=%.0f y=%.0f", point.x, point.y);
    }
    touch_count = count;
    for (int i = 0; i < count; ++i) {
        Vector2 point = GetTouchPosition(i);
        for (int key = 0; key < 5; ++key)
            if (CheckCollisionPointRec(point, touch_button(key))) touch_mask |= 1 << key;
    }
}

static void draw_touch(void) {
    const char *labels[] = { "<", ">", "^", "v", "RESTART" };
    for (int key = 0; key < 5; ++key) {
        Rectangle r = touch_button(key);
        Color c = key == 4 ? amber : neon;
        int font = (int)(r.height * (key == 4 ? .29f : .47f));
        DrawRectangleRec(r, Fade(sky, .86f));
        DrawRectangleLinesEx(r, 2, Fade(c, touch_mask & (1 << key) ? 1.f : .55f));
        DrawText(labels[key], (int)(r.x + (r.width - MeasureText(labels[key], font))/2),
                 (int)(r.y + (r.height - font)/2), font, c);
    }
}
#endif

int64_t nv_open(void) {
    frame = score = remaining = phase = saw_win = audio = track = 0;
    loaded[0] = loaded[1] = 0;
    const char *mode = getenv("NEON_VAULT_TEST");
    headless = mode && strcmp(mode, "headless") == 0;
    test = headless || (mode && strcmp(mode, "window") == 0);
    if (headless) return 1;
#if defined(__ANDROID__)
    touch_mask = last_touch_mask = first_frame = touch_count = 0;
    InitWindow(0, 0, "Neon Vault");
#else
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1024, 720, "Neon Vault | Singularity / Ran");
    if (IsWindowReady()) SetWindowMinSize(680, 480);
#endif
    if (!IsWindowReady()) return 0;
    SetTargetFPS(test ? 0 : 60);
    if (!test) {
        InitAudioDevice();
        audio = IsAudioDeviceReady();
        if (audio) {
            const char *tracks[] = { "vault.wav", "escape.wav" };
            for (int i = 0; i < 2; ++i) {
#if defined(__ANDROID__)
                // APK assets are read by Raylib's Android AssetManager.
                int size = 0;
                track_data[i] = LoadFileData(tracks[i], &size);
                if (track_data[i]) soundtrack[i] = LoadMusicStreamFromMemory(".wav", track_data[i], size);
                else continue;
#else
                char path[4096];
                int n = snprintf(path, sizeof(path), "%s%s", GetApplicationDirectory(), tracks[i]);
                if (n <= 0 || (size_t)n >= sizeof(path)) continue;
                soundtrack[i] = LoadMusicStream(path);
#endif
                loaded[i] = IsMusicValid(soundtrack[i]);
                if (loaded[i]) SetMusicVolume(soundtrack[i], 0.38f);
            }
            if (loaded[0]) PlayMusicStream(soundtrack[0]);
        }
    }
    return 1;
}

int64_t nv_frame(void) {
    ++frame;
    if (test) return frame <= (headless ? 3999 : 281);
#if defined(__ANDROID__)
    if (WindowShouldClose() || IsKeyPressed(KEY_BACK)) return 0;
    sample_touch();
    return 1;
#else
    return !WindowShouldClose();
#endif
}

int64_t nv_key(int64_t key) {
    if (test) {
        if (frame <= 20) return key == 2;
        if (frame <= 140) return key == 1;
        if (frame <= 280) return key == 3;
        if (frame == 281) return key == 4;
        if (frame <= 311) return key == 1;
        return 0;
    }
#if defined(__ANDROID__)
    if (key >= 0 && key <= 4 && (touch_mask & (1 << key))) {
        if (key != 4 || !(last_touch_mask & (1 << key))) return 1;
    }
#endif
    switch (key) {
        case 0: return held(KEY_A, KEY_LEFT);
        case 1: return held(KEY_D, KEY_RIGHT);
        case 2: return held(KEY_W, KEY_UP);
        case 3: return held(KEY_S, KEY_DOWN);
        case 4: return IsKeyPressed(KEY_R);
        default: return 0;
    }
}

static void require(int condition, const char *message) {
    if (!condition) { fprintf(stderr, "Neon Vault: %s at frame %d\n", message, frame); exit(1); }
}

int64_t nv_begin(int64_t x, int64_t z, int64_t cells, int64_t oxygen, int64_t status) {
    if (test) {
        if (frame == 20) require(cells == 1, "first cell missing");
        if (frame == 140) require(cells == 2, "second cell missing");
        if (frame == 280) { require(status == 1 && cells == 3, "gate did not open"); saw_win = 1; }
        if (frame == 281) require(status == 0 && cells == 0 && x == 200 && z == 200, "restart failed");
        if (frame == 311) require(x >= 225 && x <= 235 && z == 200, "wall collision failed");
        if (frame == 3999) require(status == 2 && oxygen == 0, "oxygen exhaustion failed");
    }
    if (headless) return 0;
    player = (Vector3){x/100.f, .32f, z/100.f};
#if defined(__ANDROID__)
    if (score != (int)cells) TraceLog(LOG_INFO, "NEON_VAULT: cells=%d", (int)cells);
#endif
    score = (int)cells; remaining = (int)oxygen; phase = (int)status;
    if (audio) {
        int next = phase || score == 3;
        if (next != track) {
            if (loaded[track]) StopMusicStream(soundtrack[track]);
            track = next;
            if (loaded[track]) PlayMusicStream(soundtrack[track]);
        }
        if (loaded[track]) UpdateMusicStream(soundtrack[track]);
    }
    Camera3D camera = { { 4.5f, 13.5f, 13.f }, { 4.5f, 0.f, 4.5f }, { 0, 1, 0 }, 12.8f, CAMERA_ORTHOGRAPHIC };
    BeginDrawing(); ClearBackground(sky); BeginMode3D(camera);
    DrawPlane((Vector3){4.5f, -.015f, 4.5f}, (Vector2){10, 10}, (Color){ 24, 36, 58, 255 });
    for (int i = 0; i <= 10; ++i) {
        float f = i - .5f;
        Color line = {42, 65, 93, 255};
        DrawLine3D((Vector3){f, 0, -.5f}, (Vector3){f, 0, 9.5f}, line);
        DrawLine3D((Vector3){-.5f, 0, f}, (Vector3){9.5f, 0, f}, line);
    }
    DrawSphere(player, .20f, neon);
    DrawCircle3D((Vector3){player.x, .02f, player.z}, .28f, (Vector3){1,0,0}, 90, neon);
    return 0;
}

int64_t nv_object(int64_t kind, int64_t x, int64_t z) {
    if (headless) return 0;
    Vector3 p = { x/100.f, .45f, z/100.f };
    switch (kind) {
        case 0:
            DrawCube(p, .97f, .9f, .97f, (Color){36, 65, 106, 255});
            DrawCubeWires(p, .97f, .9f, .97f, (Color){71, 116, 165, 255});
            break;
        case 1: {
            p.y += sinf(frame * .07f) * .14f;
            Color glow = Fade(amber, .35f);
            DrawSphere(p, .16f, amber); DrawSphereWires(p, .28f, 5, 5, glow);
            break;
        }
        case 2: case 3: {
            Color c = kind == 3 ? neon : pink;
            DrawCube((Vector3){p.x, .07f, p.z}, .76f, .14f, .76f, Fade(c, .45f));
            DrawCylinderWires(p, .36f, .36f, .75f, 8, c);
            break;
        }
        case 4:
            DrawSphere(p, .25f, pink); DrawSphereWires(p, .52f, 6, 6, Fade(pink, .35f));
            break;
        default: break;
    }
    return 0;
}

int64_t nv_end(void) {
    if (headless) return 0;
    EndMode3D();
    DrawRectangle(0, 0, GetScreenWidth(), 90, Fade(sky, .96f));
    DrawText("N E O N   V A U L T", 24, 17, 25, neon);
    DrawText(TextFormat("CELLS %d / 3", score), 24, 54, 19, amber);
    int right = GetScreenWidth() - 190;
    DrawText(TextFormat("OXYGEN %02d s", (remaining+59)/60), right, 22, 20, RAYWHITE);
    DrawRectangle(right, 54, 155, 8, DARKBLUE);
    DrawRectangle(right, 54, remaining*155/3600, 8, remaining < 600 ? pink : neon);
#if !defined(__ANDROID__)
    DrawText("WASD / arrows: move    R: restart    Esc: quit", 25, GetScreenHeight()-32, 18, LIGHTGRAY);
#endif
    if (phase) {
        int w = GetScreenWidth(), h = GetScreenHeight();
        const char *title = phase == 1 ? "VAULT SECURED" : "OXYGEN DEPLETED";
        DrawRectangle(w/2-235, h/2-60, 470, 120, Fade(sky, .96f));
        DrawText(title, (w-MeasureText(title, 34))/2, h/2-34, 34, phase == 1 ? neon : pink);
#if defined(__ANDROID__)
        const char *retry = "Tap RESTART to try again";
#else
        const char *retry = "Press R to try again";
#endif
        DrawText(retry, (w-MeasureText(retry, 20))/2, h/2+20, 20, RAYWHITE);
    }
#if defined(__ANDROID__)
    draw_touch();
#endif
    EndDrawing();
#if defined(__ANDROID__)
    if (!first_frame) {
        first_frame = 1;
        Rectangle up = touch_button(2), restart = touch_button(4);
        TraceLog(LOG_INFO, "NEON_VAULT: first frame; tracks=%d up=%d,%d restart=%d,%d",
                 loaded[0] + loaded[1], (int)(up.x + up.width/2), (int)(up.y + up.height/2),
                 (int)(restart.x + restart.width/2), (int)(restart.y + restart.height/2));
    }
#endif
    return 0;
}

int64_t nv_close(void) {
    if (audio) {
        for (int i = 0; i < 2; ++i) {
            if (loaded[i]) UnloadMusicStream(soundtrack[i]);
#if defined(__ANDROID__)
            if (track_data[i]) UnloadFileData(track_data[i]);
            track_data[i] = NULL;
#endif
        }
        CloseAudioDevice();
    }
    if (!headless) CloseWindow();
    if (test) { require(saw_win, "test exited early"); puts("Neon Vault: native simulation OK"); }
    return 0;
}
