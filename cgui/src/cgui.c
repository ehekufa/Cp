#include "cgui.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    CguiWidget **items;
    size_t length;
    size_t capacity;
} CguiChildren;

struct CguiWidget {
    CguiWidgetKind kind;
    struct CguiWidget *parent;
    char *id;
    char *text;
    char *image_path;
    char *font_path;
    float width;
    float height;
    CguiStyle style;
    CguiClickHandler click_handler;
    void *click_userdata;
    int enabled;
    int visible;
    int activated;
    CguiChildren children;
};

static char *copy_string(const char *value) {
    if (value == NULL) value = "";
    const size_t length = strlen(value) + 1;
    char *copy = (char *)malloc(length);
    if (copy != NULL) memcpy(copy, value, length);
    return copy;
}

const char *cgui_version(void) { return CGUI_VERSION; }

CguiWidget *cgui_widget_create(CguiWidgetKind kind, const char *id, const char *text) {
    if (kind < CGUI_WINDOW || kind > CGUI_IMAGE_BUTTON) return NULL;
    CguiWidget *widget = (CguiWidget *)calloc(1, sizeof(CguiWidget));
    if (widget == NULL) return NULL;
    widget->kind = kind;
    widget->id = copy_string(id);
    widget->text = copy_string(text);
    widget->enabled = 1;
    widget->visible = 1;
    widget->style.foreground = 0xffeff4fb;
    widget->style.background = 0xff141d2b;
    widget->style.accent = 0xff8cf2bd;
    widget->style.font_size = 14.0f;
    widget->style.corner_radius = 12.0f;
    widget->style.padding = 8.0f;
    if (widget->id == NULL || widget->text == NULL) {
        cgui_widget_destroy(widget);
        return NULL;
    }
    return widget;
}

static int contains_widget(const CguiWidget *root, const CguiWidget *target) {
    if (root == target) return 1;
    for (size_t i = 0; i < root->children.length; ++i) {
        if (contains_widget(root->children.items[i], target)) return 1;
    }
    return 0;
}

int cgui_widget_add(CguiWidget *parent, CguiWidget *child) {
    if (parent == NULL || child == NULL || child->parent != NULL || contains_widget(child, parent)) return -1;
    if (parent->kind != CGUI_WINDOW && parent->kind != CGUI_COLUMN && parent->kind != CGUI_ROW && parent->kind != CGUI_TREE) return -1;
    if (parent->children.length == parent->children.capacity) {
        const size_t capacity = parent->children.capacity == 0 ? 4 : parent->children.capacity * 2;
        CguiWidget **items = (CguiWidget **)realloc(parent->children.items, capacity * sizeof(CguiWidget *));
        if (items == NULL) return -1;
        parent->children.items = items;
        parent->children.capacity = capacity;
    }
    parent->children.items[parent->children.length++] = child;
    child->parent = parent;
    return 0;
}

static CguiWidget *child(CguiWidget *parent, CguiWidgetKind kind, const char *id, const char *text) {
    if (parent == NULL) return NULL;
    CguiWidget *widget = cgui_widget_create(kind, id, text);
    if (widget == NULL) return NULL;
    if (cgui_widget_add(parent, widget) != 0) {
        cgui_widget_destroy(widget);
        return NULL;
    }
    return widget;
}

CguiWidget *cgui_window(const char *id, const char *title, float width, float height) {
    CguiWidget *window = cgui_widget_create(CGUI_WINDOW, id, title);
    if (window == NULL) return NULL;
    if (cgui_widget_set_size(window, width, height) != 0) {
        cgui_widget_destroy(window);
        return NULL;
    }
    return window;
}
CguiWidget *cgui_column(CguiWidget *parent, const char *id) { return child(parent, CGUI_COLUMN, id, ""); }
CguiWidget *cgui_row(CguiWidget *parent, const char *id) { return child(parent, CGUI_ROW, id, ""); }
CguiWidget *cgui_tree(CguiWidget *parent, const char *id, const char *title) { return child(parent, CGUI_TREE, id, title); }
CguiWidget *cgui_label(CguiWidget *parent, const char *id, const char *text) { return child(parent, CGUI_LABEL, id, text); }
CguiWidget *cgui_button(CguiWidget *parent, const char *id, const char *title) { return child(parent, CGUI_BUTTON, id, title); }
static CguiWidget *image_child(CguiWidget *parent, CguiWidgetKind kind, const char *id, const char *title, const char *asset_path) {
    CguiWidget *widget = child(parent, kind, id, title);
    if (widget == NULL) return NULL;
    widget->image_path = copy_string(asset_path);
    if (widget->image_path == NULL) {
        CguiWidget *owner = widget->parent;
        for (size_t i = 0; i < owner->children.length; ++i) {
            if (owner->children.items[i] == widget) {
                memmove(&owner->children.items[i], &owner->children.items[i + 1], (owner->children.length - i - 1) * sizeof(owner->children.items[0]));
                --owner->children.length;
                break;
            }
        }
        widget->parent = NULL;
        cgui_widget_destroy(widget);
        return NULL;
    }
    return widget;
}
CguiWidget *cgui_image(CguiWidget *parent, const char *id, const char *asset_path) { return image_child(parent, CGUI_IMAGE, id, "", asset_path); }
CguiWidget *cgui_image_button(CguiWidget *parent, const char *id, const char *title, const char *asset_path) { return image_child(parent, CGUI_IMAGE_BUTTON, id, title, asset_path); }
CguiWidget *cgui_editor(CguiWidget *parent, const char *id, const char *initial_text) { return child(parent, CGUI_EDITOR, id, initial_text); }

int cgui_widget_set_size(CguiWidget *widget, float width, float height) {
    if (widget == NULL || width < 0.0f || height < 0.0f) return -1;
    widget->width = width;
    widget->height = height;
    return 0;
}
int cgui_widget_set_text(CguiWidget *widget, const char *text) {
    if (widget == NULL) return -1;
    char *copy = copy_string(text);
    if (copy == NULL) return -1;
    free(widget->text);
    widget->text = copy;
    return 0;
}
int cgui_widget_set_style(CguiWidget *widget, const CguiStyle *style) {
    if (widget == NULL || style == NULL || style->font_size < 0.0f || style->corner_radius < 0.0f || style->padding < 0.0f) return -1;
    widget->style = *style;
    return 0;
}
int cgui_widget_set_font(CguiWidget *widget, const char *asset_path) {
    if (widget == NULL) return -1;
    char *copy = NULL;
    if (asset_path != NULL && asset_path[0] != '\0') {
        copy = copy_string(asset_path);
        if (copy == NULL) return -1;
    }
    free(widget->font_path);
    widget->font_path = copy;
    return 0;
}
int cgui_widget_set_enabled(CguiWidget *widget, int enabled) {
    if (widget == NULL) return -1;
    widget->enabled = enabled != 0;
    return 0;
}
int cgui_widget_set_visible(CguiWidget *widget, int visible) {
    if (widget == NULL) return -1;
    widget->visible = visible != 0;
    return 0;
}
int cgui_widget_on_click(CguiWidget *widget, CguiClickHandler handler, void *userdata) {
    if (widget == NULL || (widget->kind != CGUI_BUTTON && widget->kind != CGUI_IMAGE_BUTTON)) return -1;
    widget->click_handler = handler;
    widget->click_userdata = userdata;
    return 0;
}
const char *cgui_widget_id(const CguiWidget *widget) { return widget == NULL ? "" : widget->id; }
const char *cgui_widget_text(const CguiWidget *widget) { return widget == NULL ? "" : widget->text; }
const char *cgui_widget_image_path(const CguiWidget *widget) { return widget == NULL ? "" : widget->image_path; }
const char *cgui_widget_font_path(const CguiWidget *widget) { return widget == NULL || widget->font_path == NULL ? "" : widget->font_path; }
CguiWidgetKind cgui_widget_kind(const CguiWidget *widget) { return widget == NULL ? CGUI_LABEL : widget->kind; }
const CguiStyle *cgui_widget_style(const CguiWidget *widget) { return widget == NULL ? NULL : &widget->style; }
float cgui_widget_width(const CguiWidget *widget) { return widget == NULL ? 0.0f : widget->width; }
float cgui_widget_height(const CguiWidget *widget) { return widget == NULL ? 0.0f : widget->height; }
int cgui_widget_enabled(const CguiWidget *widget) { return widget != NULL && widget->enabled; }
int cgui_widget_activated(const CguiWidget *widget) { return widget != NULL && widget->activated; }

void cgui_widget_destroy(CguiWidget *widget) {
    if (widget == NULL) return;
    for (size_t i = 0; i < widget->children.length; ++i) cgui_widget_destroy(widget->children.items[i]);
    free(widget->children.items);
    free(widget->id);
    free(widget->text);
    free(widget->image_path);
    free(widget->font_path);
    free(widget);
}

static int render_widget(CguiWidget *widget, const CguiRenderer *renderer) {
    if (!widget->visible) return 0;
    if (widget->kind == CGUI_WINDOW) {
        if (renderer->begin_window == NULL || renderer->end_window == NULL) return -1;
        renderer->begin_window(renderer->userdata, widget);
        for (size_t i = 0; i < widget->children.length; ++i) {
            if (render_widget(widget->children.items[i], renderer) != 0) {
                renderer->end_window(renderer->userdata);
                return -1;
            }
        }
        renderer->end_window(renderer->userdata);
        return 0;
    }
    if (widget->kind == CGUI_COLUMN || widget->kind == CGUI_ROW || widget->kind == CGUI_TREE) {
        if (renderer->begin_layout == NULL || renderer->end_layout == NULL) return -1;
        renderer->begin_layout(renderer->userdata, widget);
        for (size_t i = 0; i < widget->children.length; ++i) {
            if (render_widget(widget->children.items[i], renderer) != 0) {
                renderer->end_layout(renderer->userdata);
                return -1;
            }
        }
        renderer->end_layout(renderer->userdata);
        return 0;
    }
    if (widget->kind == CGUI_LABEL) {
        if (renderer->text == NULL) return -1;
        renderer->text(renderer->userdata, widget);
        return 0;
    }
    if (widget->kind == CGUI_BUTTON) {
        if (renderer->button == NULL) return -1;
        const int clicked = renderer->button(renderer->userdata, widget);
        widget->activated = widget->enabled && clicked;
        if (widget->activated && widget->click_handler != NULL) widget->click_handler(widget, widget->click_userdata);
        return 0;
    }
    if (widget->kind == CGUI_IMAGE) {
        if (renderer->image == NULL) return -1;
        renderer->image(renderer->userdata, widget);
        return 0;
    }
    if (widget->kind == CGUI_IMAGE_BUTTON) {
        if (renderer->image_button == NULL) return -1;
        const int clicked = renderer->image_button(renderer->userdata, widget);
        widget->activated = widget->enabled && clicked;
        if (widget->activated && widget->click_handler != NULL) widget->click_handler(widget, widget->click_userdata);
        return 0;
    }
    if (widget->kind == CGUI_EDITOR) {
        if (renderer->editor == NULL) return -1;
        if (!widget->enabled) return 0;
        const char *edited = renderer->editor(renderer->userdata, widget);
        if (edited != NULL && strcmp(edited, widget->text) != 0) return cgui_widget_set_text(widget, edited);
        return 0;
    }
    return -1;
}

int cgui_frame_begin(CguiFrame *frame, CguiWidget *root, const CguiRenderer *renderer) {
    if (frame == NULL || root == NULL || renderer == NULL || root->kind != CGUI_WINDOW) return -1;
    memset(frame, 0, sizeof(*frame));
    frame->root = root;
    frame->renderer = renderer;
    frame->open = 1;
    if (renderer->begin_frame != NULL) renderer->begin_frame(renderer->userdata, root);
    if (renderer->background != NULL) renderer->background(renderer->userdata, root->style.background);
    return 0;
}

int cgui_frame_draw(CguiFrame *frame) {
    if (frame == NULL || !frame->open || frame->drawn) return -1;
    const int result = render_widget(frame->root, frame->renderer);
    if (result == 0) frame->drawn = 1;
    return result;
}

int cgui_frame_end(CguiFrame *frame) {
    if (frame == NULL || !frame->open) return -1;
    if (frame->renderer->end_frame != NULL) frame->renderer->end_frame(frame->renderer->userdata);
    frame->open = 0;
    return 0;
}

int cgui_render(CguiWidget *root, const CguiRenderer *renderer) {
    CguiFrame frame;
    if (cgui_frame_begin(&frame, root, renderer) != 0) return -1;
    const int draw_result = cgui_frame_draw(&frame);
    const int end_result = cgui_frame_end(&frame);
    return draw_result != 0 ? draw_result : end_result;
}
