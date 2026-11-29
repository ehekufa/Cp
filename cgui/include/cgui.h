#ifndef CGUI_H
#define CGUI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CGUI_VERSION "0.3.0"

typedef enum {
    CGUI_SYSTEM_THEME_UNKNOWN = 0,
    CGUI_SYSTEM_THEME_LIGHT = 1,
    CGUI_SYSTEM_THEME_DARK = 2
} CguiSystemTheme;

typedef enum {
    CGUI_WINDOW = 0,
    CGUI_COLUMN,
    CGUI_ROW,
    CGUI_LABEL,
    CGUI_BUTTON,
    CGUI_EDITOR,
    CGUI_TREE,
    CGUI_IMAGE,
    CGUI_IMAGE_BUTTON
} CguiWidgetKind;

typedef struct CguiWidget CguiWidget;
typedef void (*CguiClickHandler)(CguiWidget *widget, void *userdata);

typedef struct {
    uint32_t foreground;
    uint32_t background;
    uint32_t accent;
    float font_size;
    float corner_radius;
    float padding;
} CguiStyle;

typedef struct {
    void *userdata;
    void (*begin_window)(void *userdata, const CguiWidget *window);
    void (*begin_layout)(void *userdata, const CguiWidget *layout);
    void (*end_layout)(void *userdata);
    void (*text)(void *userdata, const CguiWidget *label);
    int (*button)(void *userdata, const CguiWidget *button);
    const char *(*editor)(void *userdata, CguiWidget *editor);
    void (*end_window)(void *userdata);
    void (*begin_frame)(void *userdata, const CguiWidget *window);
    void (*background)(void *userdata, uint32_t color);
    void (*image)(void *userdata, const CguiWidget *image);
    int (*image_button)(void *userdata, const CguiWidget *button);
    void (*end_frame)(void *userdata);
} CguiRenderer;

typedef struct {
    CguiWidget *root;
    const CguiRenderer *renderer;
    int open;
    int drawn;
} CguiFrame;

const char *cgui_version(void);
CguiSystemTheme cgui_system_theme(void);
void cgui_set_system_theme_override(CguiSystemTheme theme);
CguiWidget *cgui_widget_create(CguiWidgetKind kind, const char *id, const char *text);
CguiWidget *cgui_window(const char *id, const char *title, float width, float height);
CguiWidget *cgui_column(CguiWidget *parent, const char *id);
CguiWidget *cgui_row(CguiWidget *parent, const char *id);
CguiWidget *cgui_tree(CguiWidget *parent, const char *id, const char *title);
CguiWidget *cgui_label(CguiWidget *parent, const char *id, const char *text);
CguiWidget *cgui_button(CguiWidget *parent, const char *id, const char *title);
CguiWidget *cgui_image(CguiWidget *parent, const char *id, const char *asset_path);
CguiWidget *cgui_image_button(CguiWidget *parent, const char *id, const char *title, const char *asset_path);
CguiWidget *cgui_editor(CguiWidget *parent, const char *id, const char *initial_text);
int cgui_widget_add(CguiWidget *parent, CguiWidget *child);
int cgui_widget_set_size(CguiWidget *widget, float width, float height);
int cgui_widget_set_text(CguiWidget *widget, const char *text);
int cgui_widget_set_style(CguiWidget *widget, const CguiStyle *style);
int cgui_widget_set_font(CguiWidget *widget, const char *asset_path);
int cgui_widget_set_enabled(CguiWidget *widget, int enabled);
int cgui_widget_set_visible(CguiWidget *widget, int visible);
int cgui_widget_on_click(CguiWidget *widget, CguiClickHandler handler, void *userdata);
const char *cgui_widget_id(const CguiWidget *widget);
const char *cgui_widget_text(const CguiWidget *widget);
const char *cgui_widget_image_path(const CguiWidget *widget);
const char *cgui_widget_font_path(const CguiWidget *widget);
CguiWidgetKind cgui_widget_kind(const CguiWidget *widget);
const CguiStyle *cgui_widget_style(const CguiWidget *widget);
float cgui_widget_width(const CguiWidget *widget);
float cgui_widget_height(const CguiWidget *widget);
int cgui_widget_enabled(const CguiWidget *widget);
int cgui_widget_activated(const CguiWidget *widget);
void cgui_widget_destroy(CguiWidget *widget);
int cgui_frame_begin(CguiFrame *frame, CguiWidget *root, const CguiRenderer *renderer);
int cgui_frame_draw(CguiFrame *frame);
int cgui_frame_end(CguiFrame *frame);
int cgui_render(CguiWidget *root, const CguiRenderer *renderer);

#ifdef __cplusplus
}
#endif

#endif
