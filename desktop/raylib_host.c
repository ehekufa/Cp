#include "raylib.h"
#include "raymath.h"
#include "cplus.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BOXES 1024
#define MAX_BUTTONS 32
#define MAX_LABEL 160

typedef struct { int x,y,z,w,h,d; unsigned color; } Box;
typedef struct { char id[96], label[MAX_LABEL]; } Button;
static Box boxes[MAX_BOXES]; static int box_count, grid_w, grid_h, grid_d;
static Button buttons[MAX_BUTTONS]; static int button_count;
static char status_text[2048];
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
    box_count=button_count=0; grid_w=grid_h=grid_d=0; status_text[0]=0;
    char *lines = result;
    for (char *line=next_field(&lines,'\n'); line; line=next_field(&lines,'\n')) {
        if ((unsigned char)line[0] == 0x1e) {
            char *fields[9]={0}; int count=0; char *columns=line;
            for (char *part=next_field(&columns,'\t'); part && count<9; part=next_field(&columns,'\t')) fields[count++]=part;
            if (count==4 && !strcmp(fields[0]+1,"SCENE3D")) { grid_w=atoi(fields[1]); grid_h=atoi(fields[2]); grid_d=atoi(fields[3]); }
            else if (count==8 && !strcmp(fields[0]+1,"BOX3D") && box_count<MAX_BOXES) {
                Box *b=&boxes[box_count++]; b->x=atoi(fields[1]); b->y=atoi(fields[2]); b->z=atoi(fields[3]); b->w=atoi(fields[4]); b->h=atoi(fields[5]); b->d=atoi(fields[6]); b->color=(unsigned)strtoul(fields[7],NULL,16);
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
    cplus_free_string(result); return grid_w>0 && grid_h>0 && grid_d>0;
}
static Color unpack_color(unsigned rgb) { return (Color){(unsigned char)(rgb>>16),(unsigned char)(rgb>>8),(unsigned char)rgb,255}; }
static int load_source(const char *path, char **out) {
    FILE *f=fopen(path,"rb"); if (!f) return 0;
    if (fseek(f,0,SEEK_END)!=0) { fclose(f); return 0; }
    long size=ftell(f); if (size<0 || size>16*1024*1024 || fseek(f,0,SEEK_SET)!=0) { fclose(f); return 0; }
    char *data=(char*)malloc((size_t)size+1); if (!data) { fclose(f); return 0; }
    size_t read=fread(data,1,(size_t)size,f); fclose(f); if (read!=(size_t)size) { free(data); return 0; }
    data[size]=0; *out=data; return 1;
}
int main(int argc, char **argv) {
    if (argc!=2) { fprintf(stderr,"Usage: cplus-raylib game.cp\n"); return 2; }
    char *source=NULL; if (!load_source(argv[1],&source)) { fprintf(stderr,"Cannot read source file (maximum 16 MiB).\n"); return 1; }
    execute(source,NULL);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE|FLAG_MSAA_4X_HINT); InitWindow(1000,760,"C+ 3D · Raylib"); SetTargetFPS(60);
    Camera3D camera={0}; camera.position=(Vector3){14,13,17}; camera.target=(Vector3){0,0,0}; camera.up=(Vector3){0,1,0}; camera.fovy=45; camera.projection=CAMERA_PERSPECTIVE;
    float yaw=0; double last_tick=GetTime(); Vector2 previous=GetMousePosition();
    while (!WindowShouldClose()) {
        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) { Vector2 m=GetMousePosition(); yaw+=(m.x-previous.x)*0.008f; camera.position.x=camera.target.x+20*sinf(yaw); camera.position.z=camera.target.z+20*cosf(yaw); camera.position.y=13+(previous.y-m.y)*0.04f; }
        previous=GetMousePosition();
        if (GetMouseWheelMove()!=0) { Vector3 delta=Vector3Subtract(camera.position,camera.target); camera.position=Vector3Add(camera.target,Vector3Scale(delta,GetMouseWheelMove()>0?0.9f:1.1f)); }
        if (IsKeyPressed(KEY_A)) execute(source,"x_minus");
        if (IsKeyPressed(KEY_D)) execute(source,"x_plus");
        if (IsKeyPressed(KEY_W)) execute(source,"z_minus");
        if (IsKeyPressed(KEY_S)) execute(source,"z_plus");
        if (IsKeyPressed(KEY_Q)) execute(source,"y_plus");
        if (IsKeyPressed(KEY_E)) execute(source,"y_minus");
        if (grid_w>0 && GetTime()-last_tick>=0.8) { execute(source,"__cplus_tick"); last_tick=GetTime(); }
        BeginDrawing(); ClearBackground((Color){18,22,32,255});
        if (grid_w>0) {
            BeginMode3D(camera);
            DrawGrid((grid_w>grid_d?grid_w:grid_d)+2,1.0f);
            Vector3 origin={(float)(-grid_w/2),0,(float)(-grid_d/2)};
            DrawCubeWires((Vector3){origin.x+grid_w/2.0f,grid_h/2.0f,origin.z+grid_d/2.0f},(float)grid_w,(float)grid_h,(float)grid_d,(Color){75,90,115,180});
            for (int i=0;i<box_count;i++) { Box b=boxes[i]; Vector3 p={origin.x+b.x+b.w/2.0f, b.y+b.h/2.0f, origin.z+b.z+b.d/2.0f}; Color c=unpack_color(b.color); DrawCube(p,b.w,b.h,b.d,c); DrawCubeWires(p,b.w,b.h,b.d,(Color){235,240,255,190}); }
            EndMode3D();
        } else DrawText("No scene3d command found",32,48,24,WHITE);
        DrawRectangle(0,0,GetScreenWidth(),88,(Color){12,15,23,230});
        DrawText("C+ / Raylib   ·   Right-drag: orbit   ·   Wheel: zoom   ·   WASD/QE: 3D controls",22,16,17,RAYWHITE);
        DrawText(status_text,22,45,16,(Color){190,205,226,255});
        int button_y=GetScreenHeight()-62; int x=18;
        for (int i=0;i<button_count;i++) { int w=MeasureText(buttons[i].label,17)+28; Rectangle r={(float)x,(float)button_y,(float)w,42}; DrawRectangleRounded(r,0.22f,8,(Color){48,60,79,255}); DrawText(buttons[i].label,x+14,button_y+12,17,RAYWHITE); if (CheckCollisionPointRec(GetMousePosition(),r)&&IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) execute(source,buttons[i].id); x+=w+8; }
        EndDrawing();
    }
    CloseWindow(); free(source); return 0;
}
