#include "cgui.h"

#include <stdio.h>
#include <string.h>

typedef struct { int actions; } DemoHost;

static void begin_window(void *userdata, const CguiWidget *window) {
    (void)userdata;
    printf("[window %gx%g] %s\n", cgui_widget_width(window), cgui_widget_height(window), cgui_widget_text(window));
}
static void begin_layout(void *userdata, const CguiWidget *layout) {
    (void)userdata;
    printf("[%s]\n", cgui_widget_kind(layout) == CGUI_COLUMN ? "column" : "row");
}
static void end_layout(void *userdata) { (void)userdata; }
static void text(void *userdata, const CguiWidget *label) {
    (void)userdata;
    printf("%s\n", cgui_widget_text(label));
}
static int button(void *userdata, const CguiWidget *widget) {
    (void)userdata;
    printf("[button] %s\n", cgui_widget_text(widget));
    return strcmp(cgui_widget_id(widget), "run") == 0;
}
static const char *editor(void *userdata, CguiWidget *widget) {
    (void)userdata;
    printf("[editor %s]\n", cgui_widget_id(widget));
    return cgui_widget_text(widget);
}
static void end_window(void *userdata) { (void)userdata; }
static void run_action(CguiWidget *widget, void *userdata) {
    DemoHost *host = (DemoHost *)userdata;
    host->actions++;
    printf("Cgui action: %s\n", cgui_widget_text(widget));
}

int main(void) {
    DemoHost host = {0};
    CguiRenderer renderer = {&host, begin_window, begin_layout, end_layout, text, button, editor, end_window};
    CguiWidget *window = cgui_window("main", "CpH26NY · cgui", 480.0f, 800.0f);
    CguiWidget *layout = cgui_column(window, "content");
    CguiWidget *greeting = cgui_label(layout, "greeting", "С Новым годом!");
    CguiWidget *run = cgui_button(layout, "run", "Запустить код");
    CguiWidget *source = cgui_editor(layout, "source", "fn main() { print(2026); }");
    if (window == NULL || layout == NULL || greeting == NULL || run == NULL || source == NULL) {
        cgui_widget_destroy(window);
        return 1;
    }
    CguiStyle festive = {0xffeff4fb, 0xff10251d, 0xffffd477, 22.0f, 16.0f, 14.0f};
    if (cgui_widget_set_style(greeting, &festive) != 0 || cgui_widget_on_click(run, run_action, &host) != 0) {
        cgui_widget_destroy(window);
        return 1;
    }
    const int rendered = cgui_render(window, &renderer);
    cgui_widget_destroy(window);
    return rendered == 0 && host.actions == 1 ? 0 : 1;
}
