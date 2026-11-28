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
    float width;
    float height;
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
    if (kind < CGUI_WINDOW || kind > CGUI_EDITOR) return NULL;
    CguiWidget *widget = (CguiWidget *)calloc(1, sizeof(CguiWidget));
    if (widget == NULL) return NULL;
    widget->kind = kind;
    widget->id = copy_string(id);
    widget->text = copy_string(text);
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
    if (parent->kind != CGUI_WINDOW && parent->kind != CGUI_COLUMN && parent->kind != CGUI_ROW) return -1;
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

int cgui_widget_set_size(CguiWidget *widget, float width, float height) {
    if (widget == NULL || width < 0.0f || height < 0.0f) return -1;
    widget->width = width;
    widget->height = height;
    return 0;
}

const char *cgui_widget_text(const CguiWidget *widget) {
    return widget == NULL ? "" : widget->text;
}

int cgui_widget_activated(const CguiWidget *widget) {
    return widget == NULL ? 0 : widget->activated;
}

void cgui_widget_destroy(CguiWidget *widget) {
    if (widget == NULL) return;
    for (size_t i = 0; i < widget->children.length; ++i) cgui_widget_destroy(widget->children.items[i]);
    free(widget->children.items);
    free(widget->id);
    free(widget->text);
    free(widget);
}

static int render_widget(CguiWidget *widget, const CguiRenderer *renderer) {
    if (widget->kind == CGUI_WINDOW) {
        if (renderer->begin_window == NULL || renderer->end_window == NULL) return -1;
        renderer->begin_window(renderer->userdata, widget->text, widget->width, widget->height);
        for (size_t i = 0; i < widget->children.length; ++i) {
            if (render_widget(widget->children.items[i], renderer) != 0) return -1;
        }
        renderer->end_window(renderer->userdata);
        return 0;
    }
    if (widget->kind == CGUI_COLUMN || widget->kind == CGUI_ROW) {
        if (renderer->begin_layout == NULL || renderer->end_layout == NULL) return -1;
        renderer->begin_layout(renderer->userdata, widget->kind);
        for (size_t i = 0; i < widget->children.length; ++i) {
            if (render_widget(widget->children.items[i], renderer) != 0) return -1;
        }
        renderer->end_layout(renderer->userdata);
        return 0;
    }
    if (widget->kind == CGUI_LABEL) {
        if (renderer->text == NULL) return -1;
        renderer->text(renderer->userdata, widget->text);
        return 0;
    }
    if (widget->kind == CGUI_BUTTON) {
        if (renderer->button == NULL) return -1;
        widget->activated = renderer->button(renderer->userdata, widget->id, widget->text) != 0;
        return 0;
    }
    if (widget->kind == CGUI_EDITOR) {
        if (renderer->editor == NULL) return -1;
        const char *edited = renderer->editor(renderer->userdata, widget->id, widget->text);
        if (edited != NULL && strcmp(edited, widget->text) != 0) {
            char *copy = copy_string(edited);
            if (copy == NULL) return -1;
            free(widget->text);
            widget->text = copy;
        }
        return 0;
    }
    return -1;
}

int cgui_render(CguiWidget *root, const CguiRenderer *renderer) {
    if (root == NULL || renderer == NULL || root->kind != CGUI_WINDOW) return -1;
    return render_widget(root, renderer);
}
