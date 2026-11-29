#include "raylib.h"
#include "raymath.h"
#include "cplus.h"
#include "cgui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BOXES 1024
#define MAX_BUTTONS 32
#define MAX_LABEL 160
#define MAX_JOYSTICKS 8

typedef struct { int x,y,z,w,h,d; unsigned color; } Box;
typedef struct { char id[96], label[MAX_LABEL]; } Button;
typedef struct { char id[96]; int x,y,size; } Joystick;
static Box boxes[MAX_BOXES]; static int box_count, grid_w, grid_h, grid_d;
static int camera_enabled, camera_x, camera_y, camera_z, camera_yaw;
static Button buttons[MAX_BUTTONS]; static int button_count;
static Joystick joysticks[MAX_JOYSTICKS]; static int joystick_count;
static char status_text[2048];
static CguiWidget *overlay_root;
typedef struct { int screen_width, screen_height; float row_x, button_y; char clicked_id[96]; } OverlayRendererState;
static OverlayRendererState overlay_state;
static void overlay_rebuild(void);
static char *next_field(char **cursor, char separator) {
    if (!cursor || !*cursor) return NULL;
    char *field = *cursor;
    char *end = strchr(field, separator);
    if (end) { *end = 0; *cursor = end + 1; }
    else *cursor = NULL;
    return field;
}
static char *hex_decode(const char *text, char *out, size_t cap) {
    size_t n = strlen(text); if ((n & 1u) || n / 2 >= cap) { out[0] = 0; return out; }
    for (size_t i=0; i<n/2; ++i) { unsigned v; if (sscanf(text+i*2, "%2x", &v) != 1) { out[0]=0; return out; } out[i]=(char)v; }
    out[n/2]=0; return out;
}
static int execute(const char *source, const char *event) {
    char *result = cplus_run_source_with_event(source, event);
    if (!result) { snprintf(status_text,sizeof(status_text),"C+ runtime returned no result"); return 0; }
    box_count=button_count=joystick_count=0; grid_w=grid_h=grid_d=0; camera_enabled=0; status_text[0]=0;
    char *lines = result;
    for (char *line=next_field(&lines,'\n'); line; line=next_field(&lines,'\n')) {
        if ((unsigned char)line[0] == 0x1e) {
            char *fields[9]={0}; int count=0; char *columns=line;
            for (char *part=next_field(&columns,'\t'); part && count<9; part=next_field(&columns,'\t')) fields[count++]=part;
            if (count==4 && !strcmp(fields[0]+1,"SCENE3D")) { grid_w=atoi(fields[1]); grid_h=atoi(fields[2]); grid_d=atoi(fields[3]); }
            else if (count==5 && !strcmp(fields[0]+1,"CAMERA3D")) {
                camera_enabled=1; camera_x=atoi(fields[1]); camera_y=atoi(fields[2]); camera_z=atoi(fields[3]); camera_yaw=atoi(fields[4]);
            } else if (count==8 && !strcmp(fields[0]+1,"BOX3D") && box_count<MAX_BOXES) {
                Box *b=&boxes[box_count++]; b->x=atoi(fields[1]); b->y=atoi(fields[2]); b->z=atoi(fields[3]); b->w=atoi(fields[4]); b->h=atoi(fields[5]); b->d=atoi(fields[6]); b->color=(unsigned)strtoul(fields[7],NULL,16);
            } else if (count==5 && !strcmp(fields[0]+1,"JOYSTICK") && joystick_count<MAX_JOYSTICKS) {
                Joystick *j=&joysticks[joystick_count++]; j->x=atoi(fields[1]); j->y=atoi(fields[2]); j->size=atoi(fields[3]); hex_decode(fields[4],j->id,sizeof(j->id));
            } else if (count==3 && !strcmp(fields[0]+1,"BUTTON") && button_count<MAX_BUTTONS) {
                Button *b=&buttons[button_count++]; hex_decode(fields[1],b->id,sizeof(b->id)); hex_decode(fields[2],b->label,sizeof(b->label));
            } else if (count==2 && !strcmp(fields[0]+1,"LABEL")) {
                char label[MAX_LABEL]; hex_decode(fields[1],label,sizeof(label));
                if (*label && strlen(status_text)+strlen(label)+2<sizeof(status_text)) { if (*status_text) strcat(status_text,"\n"); strcat(status_text,label); }
            }
        } else if (*line && strlen(status_text)+strlen(line)+2<sizeof(status_text)) {
            if (*status_text) strcat(status_text,"\n");
            strcat(status_text,line);
        }
    }
    cplus_free_string(result);
    overlay_rebuild();
    return grid_w>0 && grid_h>0 && grid_d>0;
}
static Color unpack_color(unsigned rgb) { return (Color){(unsigned char)(rgb>>16),(unsigned char)(rgb>>8),(unsigned char)rgb,255}; }
static Color unpack_argb(uint32_t argb) { return (Color){(unsigned char)(argb>>16),(unsigned char)(argb>>8),(unsigned char)argb,(unsigned char)(argb>>24)}; }

static void overlay_rebuild(void) {
    if (overlay_root) cgui_widget_destroy(overlay_root);
    overlay_root = cgui_window("raylib-overlay", "", 1.0f, 1.0f);
    if (!overlay_root) return;
    CguiStyle panel = {0xffeff4fb, 0xff0c0f17, 0xff8cf2bd, 17.0f, 10.0f, 8.0f};
    cgui_widget_set_style(overlay_root, &panel);
    CguiWidget *column = cgui_column(overlay_root, "overlay-content");
    const char *title = camera_enabled ? "C+ / Raylib  ·  First-person camera" : "C+ / Raylib  ·  Right-drag: orbit  ·  Wheel: zoom";
    if (!column || !cgui_label(column, "overlay-title", title)) return;
    if (!cgui_label(column, "overlay-status", status_text)) return;
    CguiWidget *row = cgui_row(column, "game-actions");
    if (!row) return;
    for (int i=0; i<button_count; ++i) {
        CguiWidget *button = cgui_button(row, buttons[i].id, buttons[i].label);
        if (!button) break;
        CguiStyle style = {0xffeff4fb, 0xff303c4f, 0xff8cf2bd, 17.0f, 9.0f, 10.0f};
        cgui_widget_set_style(button, &style);
    }
}

static void overlay_begin_frame(void *userdata, const CguiWidget *root) {
    (void)root;
    OverlayRendererState *state = (OverlayRendererState *)userdata;
    state->screen_width = GetScreenWidth();
    state->screen_height = GetScreenHeight();
    state->clicked_id[0] = 0;
}
static void overlay_begin_window(void *userdata, const CguiWidget *window) {
    (void)window; (void)userdata;
    DrawRectangle(0, 0, GetScreenWidth(), 88, (Color){12,15,23,230});
}
static void overlay_begin_layout(void *userdata, const CguiWidget *layout) {
    OverlayRendererState *state = (OverlayRendererState *)userdata;
    if (cgui_widget_kind(layout) == CGUI_ROW) {
        state->row_x = 18.0f;
        state->button_y = (float)state->screen_height - 62.0f;
    }
}
static void overlay_end_layout(void *userdata) { (void)userdata; }
static void overlay_text(void *userdata, const CguiWidget *label) {
    (void)userdata;
    const char *id = cgui_widget_id(label);
    const char *text = cgui_widget_text(label);
    if (strcmp(id, "overlay-title") == 0) DrawText(text, 22, 16, 17, RAYWHITE);
    else DrawText(text, 22, 45, 16, (Color){190,205,226,255});
}
static int overlay_button(void *userdata, const CguiWidget *widget) {
    OverlayRendererState *state = (OverlayRendererState *)userdata;
    const char *label = cgui_widget_text(widget);
    const char *id = cgui_widget_id(widget);
    const int compact = camera_enabled && (!strcmp(id, "fire") || !strcmp(id, "jump"));
    const int text_size = compact ? 14 : 17;
    const int width = compact ? (!strcmp(id, "fire") ? 54 : 60) : MeasureText(label, text_size) + 28;
    const float height = compact ? 34.0f : 42.0f;
    Rectangle bounds = {state->row_x, state->button_y, (float)width, height};
    const int hovered = CheckCollisionPointRec(GetMousePosition(), bounds);
    const CguiStyle *style = cgui_widget_style(widget);
    DrawRectangleRounded(bounds, 0.22f, 8, unpack_argb(style ? style->background : 0xff303c4f));
    DrawText(label, (int)bounds.x + (compact ? 8 : 14), (int)bounds.y + (compact ? 10 : 12), text_size,
             unpack_argb(style ? style->foreground : 0xffeff4fb));
    state->row_x += (float)width + 8.0f;
    if (hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        snprintf(state->clicked_id, sizeof(state->clicked_id), "%s", cgui_widget_id(widget));
        return 1;
    }
    return 0;
}
static void overlay_end_window(void *userdata) { (void)userdata; }
static void overlay_background(void *userdata, uint32_t color) { (void)userdata; (void)color; }
static CguiRenderer overlay_renderer = {
    .userdata = &overlay_state,
    .begin_window = overlay_begin_window,
    .begin_layout = overlay_begin_layout,
    .end_layout = overlay_end_layout,
    .text = overlay_text,
    .button = overlay_button,
    .editor = NULL,
    .end_window = overlay_end_window,
    .begin_frame = overlay_begin_frame,
    .background = overlay_background,
    .image = NULL,
    .image_button = NULL,
    .end_frame = NULL
};
static int load_source(const char *path, char **out) {
    FILE *f=fopen(path,"rb"); if (!f) return 0;
    if (fseek(f,0,SEEK_END)!=0) { fclose(f); return 0; }
    long size=ftell(f); if (size<0 || size>16*1024*1024 || fseek(f,0,SEEK_SET)!=0) { fclose(f); return 0; }
    char *data=(char*)malloc((size_t)size+1); if (!data) { fclose(f); return 0; }
    size_t read=fread(data,1,(size_t)size,f); fclose(f); if (read!=(size_t)size) { free(data); return 0; }
    data[size]=0; *out=data; return 1;
}
static void encode_hex(const char *text, char *out, size_t capacity) {
    static const char digits[]="0123456789abcdef"; size_t n=strlen(text);
    if (capacity < n*2+1) { out[0]=0; return; }
    for (size_t i=0;i<n;i++) { unsigned char c=(unsigned char)text[i]; out[i*2]=digits[c>>4]; out[i*2+1]=digits[c&15]; }
    out[n*2]=0;
}
static int joystick_event_for(const Joystick *j, Vector2 pointer, int active, char *event, size_t capacity) {
    float radius=(float)j->size*0.5f;
    float cx=(float)GetScreenWidth()*j->x/1000.0f, cy=(float)GetScreenHeight()*j->y/1000.0f;
    float dx=pointer.x-cx, dy=pointer.y-cy;
    float distance=sqrtf(dx*dx+dy*dy);
    if (distance>radius && distance>0) { dx*=radius/distance; dy*=radius/distance; }
    int x=active?(int)lroundf(dx/radius*100.0f):0;
    int y=active?(int)lroundf(-dy/radius*100.0f):0;
    char encoded[192]; encode_hex(j->id,encoded,sizeof(encoded));
    return snprintf(event,capacity,"__cplus_joy__:%s:%d:%d:%d",encoded,x,y,active?1:0)>0;
}
int main(int argc, char **argv) {
    if (argc!=2) { fprintf(stderr,"Usage: cplus-raylib game.cp\n"); return 2; }
    char *source=NULL; if (!load_source(argv[1],&source)) { fprintf(stderr,"Cannot read source file (maximum 16 MiB).\n"); return 1; }
    execute(source,NULL);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE|FLAG_MSAA_4X_HINT); InitWindow(1000,760,"C+ 3D · Raylib"); SetTargetFPS(60);
    Camera3D camera={0}; camera.position=(Vector3){14,13,17}; camera.target=(Vector3){0,0,0}; camera.up=(Vector3){0,1,0}; camera.fovy=45; camera.projection=CAMERA_PERSPECTIVE;
    float yaw=0; double last_tick=GetTime(); Vector2 previous=GetMousePosition();
    while (!WindowShouldClose()) {
        if (!camera_enabled && IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) { Vector2 m=GetMousePosition(); yaw+=(m.x-previous.x)*0.008f; camera.position.x=camera.target.x+20*sinf(yaw); camera.position.z=camera.target.z+20*cosf(yaw); camera.position.y=13+(previous.y-m.y)*0.04f; }
        previous=GetMousePosition();
        if (camera_enabled) {
            float angle=(float)camera_yaw*DEG2RAD;
            camera.position=(Vector3){(float)(-grid_w/2)+camera_x,(float)camera_y,(float)(-grid_d/2)+camera_z};
            camera.target=(Vector3){camera.position.x+sinf(angle),camera.position.y,camera.position.z+cosf(angle)};
            camera.up=(Vector3){0,1,0}; camera.fovy=70.0f;
        }
        if (GetMouseWheelMove()!=0) { Vector3 delta=Vector3Subtract(camera.position,camera.target); camera.position=Vector3Add(camera.target,Vector3Scale(delta,GetMouseWheelMove()>0?0.9f:1.1f)); }
        if (IsKeyPressed(KEY_A)) execute(source,"x_minus");
        if (IsKeyPressed(KEY_D)) execute(source,"x_plus");
        if (IsKeyPressed(KEY_W)) execute(source,"z_minus");
        if (IsKeyPressed(KEY_S)) execute(source,"z_plus");
        if (IsKeyPressed(KEY_Q)) execute(source,"y_plus");
        if (IsKeyPressed(KEY_E)) execute(source,"y_minus");
        const double tick_period = camera_enabled ? 0.18 : 0.8;
        if (grid_w>0 && GetTime()-last_tick>=tick_period) { execute(source,"__cplus_tick"); last_tick=GetTime(); }
        static char previous_joy[256]={0}; static int active_joy=-1;
        if (joystick_count>0) {
            Vector2 pointer=GetMousePosition(); int found=-1;
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) for (int i=0;i<joystick_count;i++) {
                float cx=(float)GetScreenWidth()*joysticks[i].x/1000.0f, cy=(float)GetScreenHeight()*joysticks[i].y/1000.0f;
                float dx=pointer.x-cx,dy=pointer.y-cy;
                if (dx*dx+dy*dy<=(float)joysticks[i].size*joysticks[i].size*0.36f) { found=i; break; }
            }
            char event[256]={0};
            if (found>=0) { active_joy=found; joystick_event_for(&joysticks[found],pointer,1,event,sizeof(event)); }
            if (strcmp(event,previous_joy)) {
                if (*event) execute(source,event);
                else if (*previous_joy && active_joy>=0 && active_joy<joystick_count) { char release[256]; joystick_event_for(&joysticks[active_joy],(Vector2){0,0},0,release,sizeof(release)); execute(source,release); active_joy=-1; }
                snprintf(previous_joy,sizeof(previous_joy),"%s",event);
            }
        }
        BeginDrawing(); ClearBackground((Color){18,22,32,255});
        if (grid_w>0) {
            BeginMode3D(camera);
            DrawGrid((grid_w>grid_d?grid_w:grid_d)+2,1.0f);
            Vector3 origin={(float)(-grid_w/2),0,(float)(-grid_d/2)};
            DrawCubeWires((Vector3){origin.x+grid_w/2.0f,grid_h/2.0f,origin.z+grid_d/2.0f},(float)grid_w,(float)grid_h,(float)grid_d,(Color){75,90,115,180});
            for (int i=0;i<box_count;i++) { Box b=boxes[i]; Vector3 p={origin.x+b.x+b.w/2.0f, b.y+b.h/2.0f, origin.z+b.z+b.d/2.0f}; Color c=unpack_color(b.color); DrawCube(p,b.w,b.h,b.d,c); DrawCubeWires(p,b.w,b.h,b.d,(Color){235,240,255,190}); }
            EndMode3D();
        } else DrawText("No scene3d command found",32,48,24,WHITE);
        for (int i=0;i<joystick_count;i++) {
            Joystick j=joysticks[i]; float r=j.size*0.5f; Vector2 center={(float)GetScreenWidth()*j.x/1000.0f,(float)GetScreenHeight()*j.y/1000.0f};
            DrawCircleV(center,r,(Color){55,75,105,150}); DrawCircleLines((int)center.x,(int)center.y,r,(Color){180,205,235,220});
            Vector2 knob=center;
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) { Vector2 m=GetMousePosition(); float dx=m.x-center.x,dy=m.y-center.y,d=sqrtf(dx*dx+dy*dy); if (d<r*1.2f) { float limit=r*0.55f; if(d>limit&&d>0){dx*=limit/d;dy*=limit/d;} knob=(Vector2){center.x+dx,center.y+dy}; } }
            DrawCircleV(knob,r*0.34f,(Color){110,185,255,235});
        }
        if (overlay_root) (void)cgui_render(overlay_root, &overlay_renderer);
        EndDrawing();
        if (*overlay_state.clicked_id) execute(source, overlay_state.clicked_id);
    }
    CloseWindow();
    if (overlay_root) cgui_widget_destroy(overlay_root);
    free(source); return 0;
}
