#ifndef CGUI_H
#define CGUI_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CGUI_VERSION "0.1.0"

typedef enum {
    CGUI_WINDOW = 0,
    CGUI_COLUMN,
    CGUI_ROW,
    CGUI_LABEL,
    CGUI_BUTTON,
    CGUI_EDITOR
} CguiWidgetKind;

typedef struct CguiWidget CguiWidget;

typedef struct {
    void *userdata;
    void (*begin_window)(void *userdata, const char *title, float width, float height);
    void (*begin_layout)(void *userdata, CguiWidgetKind kind);
    void (*end_layout)(void *userdata);
    void (*text)(void *userdata, const char *text);
    int (*button)(void *userdata, const char *id, const char *title);
    const char *(*editor)(void *userdata, const char *id, const char *initial_text);
    void (*end_window)(void *userdata);
} CguiRenderer;

const char *cgui_version(void);
CguiWidget *cgui_widget_create(CguiWidgetKind kind, const char *id, const char *text);
int cgui_widget_add(CguiWidget *parent, CguiWidget *child);
int cgui_widget_set_size(CguiWidget *widget, float width, float height);
const char *cgui_widget_text(const CguiWidget *widget);
int cgui_widget_activated(const CguiWidget *widget);
void cgui_widget_destroy(CguiWidget *widget);
int cgui_render(CguiWidget *root, const CguiRenderer *renderer);

#ifdef __cplusplus
}
#endif

#endif
