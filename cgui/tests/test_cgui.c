#include "cgui.h"

#include <assert.h>
#include <string.h>

typedef struct {
    int begin_count;
    int end_count;
    int label_count;
} TestState;

static void begin_window(void *userdata, const char *title, float width, float height) {
    TestState *state = (TestState *)userdata;
    assert(strcmp(title, "CpH26NY") == 0);
    assert(width == 480.0f && height == 800.0f);
    state->begin_count++;
}
static void begin_layout(void *userdata, CguiWidgetKind kind) {
    (void)userdata;
    assert(kind == CGUI_COLUMN);
}
static void end_layout(void *userdata) { (void)userdata; }
static void text(void *userdata, const char *value) {
    TestState *state = (TestState *)userdata;
    assert(strcmp(value, "Happy New Year") == 0);
    state->label_count++;
}
static int button(void *userdata, const char *id, const char *title) {
    (void)userdata;
    assert(strcmp(id, "run") == 0);
    assert(strcmp(title, "Run") == 0);
    return 1;
}
static const char *editor(void *userdata, const char *id, const char *initial) {
    (void)userdata;
    assert(strcmp(id, "source") == 0);
    assert(strcmp(initial, "fn main() {}") == 0);
    return "fn main() { print(2026); }";
}
static void end_window(void *userdata) {
    TestState *state = (TestState *)userdata;
    state->end_count++;
}

int main(void) {
    assert(strcmp(cgui_version(), "0.1.0") == 0);
    TestState state = {0};
    CguiRenderer renderer = {&state, begin_window, begin_layout, end_layout, text, button, editor, end_window};
    CguiWidget *window = cgui_widget_create(CGUI_WINDOW, "root", "CpH26NY");
    CguiWidget *column = cgui_widget_create(CGUI_COLUMN, "body", "");
    CguiWidget *label = cgui_widget_create(CGUI_LABEL, "greeting", "Happy New Year");
    CguiWidget *run = cgui_widget_create(CGUI_BUTTON, "run", "Run");
    CguiWidget *source = cgui_widget_create(CGUI_EDITOR, "source", "fn main() {}");
    assert(window && column && label && run && source);
    assert(cgui_widget_set_size(window, 480.0f, 800.0f) == 0);
    assert(cgui_widget_add(window, column) == 0);
    assert(cgui_widget_add(column, label) == 0);
    assert(cgui_widget_add(column, run) == 0);
    assert(cgui_widget_add(column, source) == 0);
    assert(cgui_widget_add(source, window) != 0);
    assert(cgui_render(window, &renderer) == 0);
    assert(state.begin_count == 1 && state.end_count == 1 && state.label_count == 1);
    assert(cgui_widget_activated(run) == 1);
    assert(strcmp(cgui_widget_text(source), "fn main() { print(2026); }") == 0);
    cgui_widget_destroy(window);
    return 0;
}
