#ifndef CPLUS_CGUI_GL_H
#define CPLUS_CGUI_GL_H

#include <android/asset_manager.h>
#include <stdint.h>

int cgui_gl_surface_created(AAssetManager *assets);
void cgui_gl_render(int width, int height);
int cgui_gl_touch(float x, float y, int width, int height);
void cgui_gl_set_state(const char *titles, const char *output, int controls_mode);
void cgui_gl_set_tab(int tab);
void cgui_gl_scroll(float delta_pixels, int width, int height);
void cgui_gl_set_filter(int filter);
void cgui_gl_toggle_theme(void);
void cgui_gl_set_game_mode(int enabled);
void cgui_gl_set_snake_settings(int grid_size, int button_roundness);
void cgui_gl_get_snake_settings(int settings[2]);
void cgui_gl_set_new_year(const int settings[14]);
int cgui_gl_game_touch(int action, float x, float y, int width, int height);
void cgui_gl_clear_images(void);
int cgui_gl_set_image(int x, int y, int width, int height, int bitmap_width, int bitmap_height, const uint32_t *pixels);

#endif
