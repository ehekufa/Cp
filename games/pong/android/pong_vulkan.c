#define VK_USE_PLATFORM_ANDROID_KHR
#include "surface.h"
#include "renderer.h"

#include <android/native_window_jni.h>
#include <stdio.h>

int64_t rn_vk_window_open(const char *, int64_t, int64_t, int64_t, int64_t);
int64_t rn_vk_window_close(void);
int64_t rn_vk_window_enable_sprites(const char *, const char *);
int64_t rn_vk_window_texture(const char *);
int64_t rn_vk_window_begin(int64_t);
int64_t rn_vk_window_sprite_tinted(int64_t, int64_t, int64_t, int64_t, int64_t, int64_t);
int64_t rn_vk_window_present(void);

static ANativeWindow *window;
static int64_t ball, font;

bool rn_vk_platform_open(int width, int height, const char *title) {
    (void)width; (void)height; (void)title;
    return window != NULL;
}
void rn_vk_platform_close(void) {
    if (window) ANativeWindow_release(window);
    window = NULL;
}
const char *const *rn_vk_platform_extensions(uint32_t *count) {
    static const char *const names[] = {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_ANDROID_SURFACE_EXTENSION_NAME};
    *count = 2;
    return names;
}
VkResult rn_vk_platform_surface(VkInstance instance, VkSurfaceKHR *surface) {
    const VkAndroidSurfaceCreateInfoKHR info = {.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR, .window = window};
    return vkCreateAndroidSurfaceKHR(instance, &info, NULL, surface);
}
VkExtent2D rn_vk_platform_extent(void) {
    if (!window) return (VkExtent2D){0, 0};
    const int width = ANativeWindow_getWidth(window), height = ANativeWindow_getHeight(window);
    return (VkExtent2D){width > 0 ? (uint32_t)width : 0, height > 0 ? (uint32_t)height : 0};
}
bool rn_vk_platform_poll(void) { return window != NULL; }
bool rn_vk_platform_key(int64_t key) { (void)key; return false; }
void rn_vk_platform_resize(int width, int height) { (void)width; (void)height; }

JNIEXPORT jboolean JNICALL Java_dev_ran_pong_MainActivity_vkOpen(JNIEnv *env, jclass cls, jobject surface,
    jstring ball_path, jstring font_path, jstring vert_path, jstring frag_path) {
    (void)cls;
    const char *paths[4] = {0};
    const jstring values[] = {ball_path, font_path, vert_path, frag_path};
    bool ok = false;
    for (unsigned i = 0; i < 4; ++i) {
        paths[i] = (*env)->GetStringUTFChars(env, values[i], NULL);
        if (!paths[i]) goto done;
    }
    window = ANativeWindow_fromSurface(env, surface);
    if (!rn_vk_window_open("Ran Pong", pong_width, pong_height, pong_width, pong_height) ||
        !rn_vk_window_enable_sprites(paths[2], paths[3])) goto done;
    ball = rn_vk_window_texture(paths[0]);
    font = rn_vk_window_texture(paths[1]);
    ok = ball > 0 && font > 0;
done:
    for (unsigned i = 0; i < 4; ++i) if (paths[i]) (*env)->ReleaseStringUTFChars(env, values[i], paths[i]);
    if (!ok) rn_vk_window_close();
    return ok;
}

JNIEXPORT void JNICALL Java_dev_ran_pong_MainActivity_vkClose(JNIEnv *env, jclass cls) {
    (void)env; (void)cls;
    rn_vk_window_close();
}

JNIEXPORT jint JNICALL Java_dev_ran_pong_MainActivity_vkDraw(JNIEnv *env, jclass cls, jintArray list, jint count, jint background) {
    (void)cls;
    jint cmds[pong_draw_limit * pong_stride];
    if (!pong_read_frame(env, list, count, cmds) || !rn_vk_window_begin(background)) return -1;
    for (int i = 0; i < count; ++i) {
        const jint *c = cmds + i * pong_stride;
        const uint32_t rgba = (uint32_t)c[9];
        /* Android emulator drivers may drop successive clear-attachment
         * rectangles. Render solid geometry with the same pipeline as text:
         * a single opaque white texel (the top row of 'A' in ui-font.png). */
        const bool solid = c[0] == pong_rect;
        const int sx = solid ? 7 : c[5], sy = solid ? 16 : c[6];
        const int sw = solid ? 1 : c[7], sh = solid ? 1 : c[8];
        const int64_t region = (((int64_t)sh * 4096 + sw) * 4096 + sy) * 4096 + sx;
        const int64_t extent = (int64_t)c[4] * 16384 + c[3];
        if (!rn_vk_window_sprite_tinted(c[0] == pong_ball ? ball : font, c[1], c[2], extent, region, rgba)) return -1;
    }
    return (jint)rn_vk_window_present();
}
