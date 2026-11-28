#include "cgui.h"

#include <assert.h>
#include <string.h>

typedef struct {
    int begin_count;
    int end_count;
    int layout_count;
    int label_count;
    int button_count;
    int clicked;
} TestState;

static void begin_window(void *userdata, const CguiWidget *window) {
    TestState *state = (TestState *)userdata;
    assert(strcmp(cgui_widget_text(window), "CpH26NY") == 0);
    assert(cgui_widget_width(window) == 480.0f && cgui_widget_height(window) == 800.0f);
    state->begin_count++;
}
static void begin_layout(void *userdata, const CguiWidget *layout) {
    TestState *state = (TestState *)userdata;
    const CguiWidgetKind kind = cgui_widget_kind(layout);
    assert(kind == CGUI_COLUMN || kind == CGUI_TREE);
    if (kind == CGUI_TREE) assert(strcmp(cgui_widget_text(layout), "Examples") == 0);
    state->layout_count++;
}
static void end_layout(void *userdata) { (void)userdata; }
static void text(void *userdata, const CguiWidget *label) {
    TestState *state = (TestState *)userdata;
    if (strcmp(cgui_widget_id(label), "greeting") == 0) {
        assert(strcmp(cgui_widget_text(label), "Happy New Year") == 0);
        assert(cgui_widget_style(label)->font_size == 20.0f);
    } else {
        assert(strcmp(cgui_widget_id(label), "example") == 0);
        assert(strcmp(cgui_widget_text(label), "hello.cp") == 0);
    }
    state->label_count++;
}
static int button(void *userdata, const CguiWidget *widget) {
    TestState *state = (TestState *)userdata;
    state->button_count++;
    if (strcmp(cgui_widget_id(widget), "run") == 0) {
        assert(strcmp(cgui_widget_text(widget), "Run") == 0);
        assert(cgui_widget_enabled(widget));
    } else {
        assert(strcmp(cgui_widget_id(widget), "disabled") == 0);
        assert(!cgui_widget_enabled(widget));
    }
    return 1;
}
static const char *editor(void *userdata, CguiWidget *widget) {
    (void)userdata;
    assert(strcmp(cgui_widget_id(widget), "source") == 0);
    assert(strcmp(cgui_widget_text(widget), "fn main() {}") == 0);
    return "fn main() { print(2026); }";
}
static void end_window(void *userdata) {
    TestState *state = (TestState *)userdata;
    state->end_count++;
}
static void on_run(CguiWidget *widget, void *userdata) {
    TestState *state = (TestState *)userdata;
    assert(cgui_widget_activated(widget));
    state->clicked++;
}

int main(void) {
    assert(strcmp(cgui_version(), "0.2.0") == 0);
    TestState state = {0};
    CguiRenderer renderer = {&state, begin_window, begin_layout, end_layout, text, button, editor, end_window};
    CguiWidget *window = cgui_window("root", "CpH26NY", 480.0f, 800.0f);
    CguiWidget *column = cgui_column(window, "body");
    CguiWidget *title = cgui_label(column, "greeting", "Happy New Year");
    CguiWidget *run = cgui_button(column, "run", "Run");
    CguiWidget *disabled = cgui_button(column, "disabled", "Disabled");
    CguiWidget *source = cgui_editor(column, "source", "fn main() {}");
    CguiWidget *examples = cgui_tree(column, "examples", "Examples");
    CguiWidget *example = cgui_label(examples, "example", "hello.cp");
    assert(window && column && title && run && disabled && source && examples && example);
    assert(cgui_widget_set_enabled(disabled, 0) == 0);
    CguiStyle festive = {0xffeff4fb, 0xff10251d, 0xffffd477, 20.0f, 14.0f, 12.0f};
    assert(cgui_widget_set_style(title, &festive) == 0);
    assert(cgui_widget_on_click(run, on_run, &state) == 0);
    assert(cgui_widget_add(source, window) != 0);
    assert(cgui_render(window, &renderer) == 0);
    assert(state.begin_count == 1 && state.end_count == 1 && state.layout_count == 2);
    assert(state.label_count == 2 && state.button_count == 2 && state.clicked == 1);
    assert(cgui_widget_activated(run) == 1 && cgui_widget_activated(disabled) == 0);
    assert(strcmp(cgui_widget_text(source), "fn main() { print(2026); }") == 0);
    cgui_widget_destroy(window);
    return 0;
}
