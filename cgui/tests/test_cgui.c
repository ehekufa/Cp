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
    int frame_begin_count;
    int background_count;
    int image_count;
    int image_button_count;
    int frame_end_count;
} TestState;

static void begin_window(void *userdata, const CguiWidget *window) {
    TestState *state = (TestState *)userdata;
    assert(strcmp(cgui_widget_text(window), "RnH26NY") == 0);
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
        assert(strcmp(cgui_widget_font_path(label), "fonts/DejaVuSans.ttf") == 0);
    } else {
        assert(strcmp(cgui_widget_id(label), "example") == 0);
        assert(strcmp(cgui_widget_text(label), "hello.rn") == 0);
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
    assert(strcmp(cgui_widget_text(widget), "fn main() {}") == 0 || strcmp(cgui_widget_text(widget), "fn main() { print(2026); }") == 0);
    return "fn main() { print(2026); }";
}
static void image(void *userdata, const CguiWidget *widget) {
    TestState *state = (TestState *)userdata;
    assert(cgui_widget_kind(widget) == CGUI_IMAGE);
    assert(strcmp(cgui_widget_image_path(widget), "test/icon.ppm") == 0);
    state->image_count++;
}
static int image_button(void *userdata, const CguiWidget *widget) {
    TestState *state = (TestState *)userdata;
    assert(strcmp(cgui_widget_id(widget), "image-run") == 0);
    assert(strcmp(cgui_widget_text(widget), "Run image") == 0);
    assert(strcmp(cgui_widget_image_path(widget), "test/icon.ppm") == 0);
    state->image_button_count++;
    return 1;
}
static void begin_frame(void *userdata, const CguiWidget *window) {
    TestState *state = (TestState *)userdata;
    assert(cgui_widget_kind(window) == CGUI_WINDOW);
    state->frame_begin_count++;
}
static void background(void *userdata, uint32_t color) {
    TestState *state = (TestState *)userdata;
    assert(color == 0xff141d2b);
    state->background_count++;
}
static void end_frame(void *userdata) {
    TestState *state = (TestState *)userdata;
    state->frame_end_count++;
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
    assert(strcmp(cgui_version(), "0.3.0") == 0);
    const CguiSystemTheme system_theme = cgui_system_theme();
    assert(system_theme == CGUI_SYSTEM_THEME_UNKNOWN || system_theme == CGUI_SYSTEM_THEME_LIGHT || system_theme == CGUI_SYSTEM_THEME_DARK);
    cgui_set_system_theme_override(CGUI_SYSTEM_THEME_LIGHT);
    CguiWidget *theme_probe = cgui_widget_create(CGUI_BUTTON, "theme", "theme");
    assert(theme_probe != NULL);
    assert(cgui_widget_style(theme_probe)->background == 0xfffef7ff);
    cgui_widget_destroy(theme_probe);
    cgui_set_system_theme_override(CGUI_SYSTEM_THEME_DARK);
    theme_probe = cgui_widget_create(CGUI_BUTTON, "theme", "theme");
    assert(theme_probe != NULL);
    assert(cgui_widget_style(theme_probe)->background == 0xff141d2b);
    cgui_widget_destroy(theme_probe);
    /* Keep the remainder of the existing renderer assertions deterministic across CI hosts. */
    cgui_set_system_theme_override(CGUI_SYSTEM_THEME_DARK);
    TestState state = {0};
    CguiRenderer renderer = {
        &state, begin_window, begin_layout, end_layout, text, button, editor, end_window,
        begin_frame, background, image, image_button, end_frame
    };
    CguiWidget *window = cgui_window("root", "RnH26NY", 480.0f, 800.0f);
    CguiWidget *column = cgui_column(window, "body");
    CguiWidget *title = cgui_label(column, "greeting", "Happy New Year");
    CguiWidget *run = cgui_button(column, "run", "Run");
    CguiWidget *disabled = cgui_button(column, "disabled", "Disabled");
    CguiWidget *source = cgui_editor(column, "source", "fn main() {}");
    CguiWidget *examples = cgui_tree(column, "examples", "Examples");
    CguiWidget *example = cgui_label(examples, "example", "hello.rn");
    CguiWidget *logo = cgui_image(column, "logo", "test/icon.ppm");
    CguiWidget *image_run = cgui_image_button(column, "image-run", "Run image", "test/icon.ppm");
    assert(window && column && title && run && disabled && source && examples && example && logo && image_run);
    assert(cgui_widget_set_enabled(disabled, 0) == 0);
    CguiStyle festive = {0xffeff4fb, 0xff10251d, 0xffffd477, 20.0f, 14.0f, 12.0f};
    assert(cgui_widget_set_style(title, &festive) == 0);
    assert(cgui_widget_set_font(title, "fonts/DejaVuSans.ttf") == 0);
    assert(strcmp(cgui_widget_font_path(title), "fonts/DejaVuSans.ttf") == 0);
    assert(cgui_widget_on_click(run, on_run, &state) == 0);
    assert(cgui_widget_on_click(image_run, on_run, &state) == 0);
    assert(cgui_widget_add(source, window) != 0);
    assert(cgui_render(window, &renderer) == 0);
    assert(state.begin_count == 1 && state.end_count == 1 && state.layout_count == 2);
    assert(state.label_count == 2 && state.button_count == 2 && state.clicked == 2);
    assert(state.frame_begin_count == 1 && state.background_count == 1 && state.frame_end_count == 1);
    assert(state.image_count == 1 && state.image_button_count == 1);
    assert(cgui_widget_activated(run) == 1 && cgui_widget_activated(disabled) == 0);
    assert(cgui_widget_activated(image_run) == 1);
    assert(strcmp(cgui_widget_text(source), "fn main() { print(2026); }") == 0);

    CguiFrame frame = {0};
    assert(cgui_frame_begin(&frame, window, &renderer) == 0 && frame.open);
    assert(cgui_frame_draw(&frame) == 0 && frame.drawn);
    assert(cgui_frame_draw(&frame) != 0);
    assert(cgui_frame_end(&frame) == 0 && !frame.open);
    assert(cgui_frame_end(&frame) != 0);
    assert(state.frame_begin_count == 2 && state.background_count == 2 && state.frame_end_count == 2);
    assert(state.image_count == 2 && state.image_button_count == 2 && state.clicked == 4);
    assert(cgui_widget_set_font(title, NULL) == 0);
    assert(strcmp(cgui_widget_font_path(title), "") == 0);
    cgui_widget_destroy(window);
    return 0;
}
