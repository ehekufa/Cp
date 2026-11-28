#ifndef CPLUS_CGUI_GL_H
#define CPLUS_CGUI_GL_H

#include <android/asset_manager.h>

int cgui_gl_surface_created(AAssetManager *assets, const char *font_asset_path);
void cgui_gl_render(int width, int height);
int cgui_gl_touch(float x, float y, int width, int height);
void cgui_gl_set_state(const char *titles, const char *output, int controls_mode);

#endif
