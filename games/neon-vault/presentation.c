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

int64_t nv_open(void) {
    const char *mode = getenv("NEON_VAULT_TEST");
    headless = mode && strcmp(mode, "headless") == 0;
    test = headless || (mode && strcmp(mode, "window") == 0);
    if (headless) return 1;
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1024, 720, "Neon Vault | Singularity / Ran");
    if (!IsWindowReady()) return 0;
    SetWindowMinSize(680, 480);
    SetTargetFPS(test ? 0 : 60);
    if (!test) {
        InitAudioDevice();
        audio = IsAudioDeviceReady();
        if (audio) {
            const char *tracks[] = { "vault.wav", "escape.wav" };
            for (int i = 0; i < 2; ++i) {
                char path[4096];
                int n = snprintf(path, sizeof(path), "%s%s", GetApplicationDirectory(), tracks[i]);
                if (n <= 0 || (size_t)n >= sizeof(path)) continue;
                soundtrack[i] = LoadMusicStream(path);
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
    return !WindowShouldClose();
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
    DrawText("WASD / arrows: move    R: restart    Esc: quit", 25, GetScreenHeight()-32, 18, LIGHTGRAY);
    if (phase) {
        int w = GetScreenWidth(), h = GetScreenHeight();
        const char *title = phase == 1 ? "VAULT SECURED" : "OXYGEN DEPLETED";
        DrawRectangle(w/2-235, h/2-60, 470, 120, Fade(sky, .96f));
        DrawText(title, (w-MeasureText(title, 34))/2, h/2-34, 34, phase == 1 ? neon : pink);
        DrawText("Press R to try again", w/2-99, h/2+20, 20, RAYWHITE);
    }
    EndDrawing();
    return 0;
}

int64_t nv_close(void) {
    if (audio) {
        for (int i = 0; i < 2; ++i) if (loaded[i]) UnloadMusicStream(soundtrack[i]);
        CloseAudioDevice();
    }
    if (!headless) CloseWindow();
    if (test) { require(saw_win, "test exited early"); puts("Neon Vault: native simulation OK"); }
    return 0;
}
