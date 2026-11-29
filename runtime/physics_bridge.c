#include "physics_bridge.h"
#include <box2d/box2d.h>
#include <box3d/box3d.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define RN_MAX_WORLDS 64u
#define RN_MAX_BODIES 4096u
#define RN_SCALE 1000.0
#define RN_GENERATION_MASK 0x0fffffffu
#define RN_BAD INT64_MIN

typedef struct { b2WorldId id; uint32_t generation; int active; } B2WorldSlot;
typedef struct { b2BodyId id; uint32_t generation; uint32_t world_index; int active; } B2BodySlot;
typedef struct { b3WorldId id; uint32_t generation; int active; } B3WorldSlot;
typedef struct { b3BodyId id; uint32_t generation; uint32_t world_index; int active; } B3BodySlot;

static B2WorldSlot b2_worlds[RN_MAX_WORLDS];
static B2BodySlot b2_bodies[RN_MAX_BODIES];
static B3WorldSlot b3_worlds[RN_MAX_WORLDS];
static B3BodySlot b3_bodies[RN_MAX_BODIES];

static int valid_scalar(int64_t value) { return value >= -1000000000LL && value <= 1000000000LL; }
static float to_float(int64_t value) { return (float)((double)value / RN_SCALE); }
static int64_t from_float(float value) {
    if (!isfinite(value) || (double)value * RN_SCALE > (double)INT64_MAX || (double)value * RN_SCALE < (double)INT64_MIN) return RN_BAD;
    return (int64_t)llround((double)value * RN_SCALE);
}
static uint64_t make_handle(uint32_t tag, uint32_t generation, uint32_t index) {
    return ((uint64_t)tag << 60) | ((uint64_t)(generation & RN_GENERATION_MASK) << 32) | (uint64_t)(index + 1u);
}
static int decode_handle(int64_t raw, uint32_t tag, uint32_t limit, uint32_t *index, uint32_t *generation) {
    uint64_t h = (uint64_t)raw;
    uint32_t one_based = (uint32_t)h;
    if (raw <= 0 || (uint32_t)(h >> 60) != tag || one_based == 0 || one_based > limit) return 0;
    *index = one_based - 1u;
    *generation = (uint32_t)((h >> 32) & RN_GENERATION_MASK);
    return *generation != 0;
}
static void bump_generation(uint32_t *generation) {
    *generation = (*generation + 1u) & RN_GENERATION_MASK;
    if (*generation == 0) *generation = 1;
}
static B2WorldSlot *get_b2_world(int64_t handle, uint32_t *index_out) {
    uint32_t i, gen;
    if (!decode_handle(handle, 1, RN_MAX_WORLDS, &i, &gen)) return NULL;
    B2WorldSlot *slot = &b2_worlds[i];
    if (!slot->active || slot->generation != gen || !b2World_IsValid(slot->id)) return NULL;
    if (index_out) *index_out = i;
    return slot;
}
static B2BodySlot *get_b2_body(int64_t handle) {
    uint32_t i, gen;
    if (!decode_handle(handle, 2, RN_MAX_BODIES, &i, &gen)) return NULL;
    B2BodySlot *slot = &b2_bodies[i];
    if (!slot->active || slot->generation != gen || !b2Body_IsValid(slot->id)) return NULL;
    return slot;
}
static B3WorldSlot *get_b3_world(int64_t handle, uint32_t *index_out) {
    uint32_t i, gen;
    if (!decode_handle(handle, 3, RN_MAX_WORLDS, &i, &gen)) return NULL;
    B3WorldSlot *slot = &b3_worlds[i];
    if (!slot->active || slot->generation != gen || !b3World_IsValid(slot->id)) return NULL;
    if (index_out) *index_out = i;
    return slot;
}
static B3BodySlot *get_b3_body(int64_t handle) {
    uint32_t i, gen;
    if (!decode_handle(handle, 4, RN_MAX_BODIES, &i, &gen)) return NULL;
    B3BodySlot *slot = &b3_bodies[i];
    if (!slot->active || slot->generation != gen || !b3Body_IsValid(slot->id)) return NULL;
    return slot;
}
static int valid_body_type(int64_t type) { return type >= 0 && type <= 2; }
static int valid_step(int64_t dt_us, int64_t substeps) { return dt_us > 0 && dt_us <= 250000 && substeps >= 1 && substeps <= 16; }
static int valid_material(int64_t density, int64_t friction) {
    return density >= 0 && density <= 1000000 && friction >= 0 && friction <= 1000;
}

int64_t rn_box2d_world_create(int64_t gx, int64_t gy) {
    if (!valid_scalar(gx) || !valid_scalar(gy)) return -1;
    uint32_t i;
    for (i = 0; i < RN_MAX_WORLDS && b2_worlds[i].active; ++i) {}
    if (i == RN_MAX_WORLDS) return -1;
    B2WorldSlot *slot = &b2_worlds[i];
    if (!slot->generation) slot->generation = 1;
    b2WorldDef def = b2DefaultWorldDef();
    def.gravity = (b2Vec2){to_float(gx), to_float(gy)};
    slot->id = b2CreateWorld(&def);
    if (!b2World_IsValid(slot->id)) return -1;
    slot->active = 1;
    return (int64_t)make_handle(1, slot->generation, i);
}
int64_t rn_box2d_world_destroy(int64_t world) {
    uint32_t i; B2WorldSlot *slot = get_b2_world(world, &i);
    if (!slot) return -1;
    b2DestroyWorld(slot->id);
    slot->active = 0; bump_generation(&slot->generation);
    for (uint32_t n = 0; n < RN_MAX_BODIES; ++n) if (b2_bodies[n].active && b2_bodies[n].world_index == i) {
        b2_bodies[n].active = 0; bump_generation(&b2_bodies[n].generation);
    }
    return 0;
}
int64_t rn_box2d_world_set_gravity(int64_t world, int64_t gx, int64_t gy) {
    B2WorldSlot *slot = get_b2_world(world, NULL);
    if (!slot || !valid_scalar(gx) || !valid_scalar(gy)) return -1;
    b2World_SetGravity(slot->id, (b2Vec2){to_float(gx), to_float(gy)}); return 0;
}
int64_t rn_box2d_world_step(int64_t world, int64_t dt_us, int64_t substeps) {
    B2WorldSlot *slot = get_b2_world(world, NULL);
    if (!slot || !valid_step(dt_us, substeps)) return -1;
    b2World_Step(slot->id, (float)((double)dt_us / 1000000.0), (int)substeps); return 0;
}
int64_t rn_box2d_body_create(int64_t world, int64_t type, int64_t x, int64_t y) {
    uint32_t wi; B2WorldSlot *w = get_b2_world(world, &wi);
    if (!w || !valid_body_type(type) || !valid_scalar(x) || !valid_scalar(y)) return -1;
    uint32_t i; for (i = 0; i < RN_MAX_BODIES && b2_bodies[i].active; ++i) {}
    if (i == RN_MAX_BODIES) return -1;
    B2BodySlot *slot = &b2_bodies[i]; if (!slot->generation) slot->generation = 1;
    b2BodyDef def = b2DefaultBodyDef();
    def.type = (b2BodyType)type; def.position = (b2Pos){to_float(x), to_float(y)};
    slot->id = b2CreateBody(w->id, &def);
    if (!b2Body_IsValid(slot->id)) return -1;
    slot->world_index = wi; slot->active = 1;
    return (int64_t)make_handle(2, slot->generation, i);
}
int64_t rn_box2d_body_add_box(int64_t body, int64_t hx, int64_t hy, int64_t density, int64_t friction) {
    B2BodySlot *slot = get_b2_body(body);
    if (!slot || hx <= 0 || hy <= 0 || !valid_scalar(hx) || !valid_scalar(hy) || !valid_material(density, friction)) return -1;
    b2ShapeDef def = b2DefaultShapeDef(); def.density = to_float(density); def.material.friction = to_float(friction);
    b2Polygon shape = b2MakeBox(to_float(hx), to_float(hy));
    b2ShapeId id = b2CreatePolygonShape(slot->id, &def, &shape);
    return b2Shape_IsValid(id) ? 0 : -1;
}
int64_t rn_box2d_body_add_circle(int64_t body, int64_t radius, int64_t density, int64_t friction) {
    B2BodySlot *slot = get_b2_body(body);
    if (!slot || radius <= 0 || !valid_scalar(radius) || !valid_material(density, friction)) return -1;
    b2ShapeDef def = b2DefaultShapeDef(); def.density = to_float(density); def.material.friction = to_float(friction);
    b2Circle circle = {{0.0f, 0.0f}, to_float(radius)};
    b2ShapeId id = b2CreateCircleShape(slot->id, &def, &circle);
    return b2Shape_IsValid(id) ? 0 : -1;
}
int64_t rn_box2d_body_destroy(int64_t body) {
    B2BodySlot *slot = get_b2_body(body); if (!slot) return -1;
    b2DestroyBody(slot->id); slot->active = 0; bump_generation(&slot->generation); return 0;
}
int64_t rn_box2d_body_set_type(int64_t body, int64_t type) {
    B2BodySlot *slot = get_b2_body(body); if (!slot || !valid_body_type(type)) return -1;
    b2Body_SetType(slot->id, (b2BodyType)type); return 0;
}
int64_t rn_box2d_body_set_velocity(int64_t body, int64_t vx, int64_t vy) {
    B2BodySlot *slot = get_b2_body(body); if (!slot || !valid_scalar(vx) || !valid_scalar(vy)) return -1;
    b2Body_SetLinearVelocity(slot->id, (b2Vec2){to_float(vx), to_float(vy)}); return 0;
}
int64_t rn_box2d_body_apply_force(int64_t body, int64_t fx, int64_t fy) {
    B2BodySlot *slot = get_b2_body(body); if (!slot || !valid_scalar(fx) || !valid_scalar(fy)) return -1;
    b2Body_ApplyForceToCenter(slot->id, (b2Vec2){to_float(fx), to_float(fy)}, true); return 0;
}
int64_t rn_box2d_body_x(int64_t body) { B2BodySlot *s = get_b2_body(body); return s ? from_float((float)b2Body_GetPosition(s->id).x) : RN_BAD; }
int64_t rn_box2d_body_y(int64_t body) { B2BodySlot *s = get_b2_body(body); return s ? from_float((float)b2Body_GetPosition(s->id).y) : RN_BAD; }
int64_t rn_box2d_body_vx(int64_t body) { B2BodySlot *s = get_b2_body(body); return s ? from_float(b2Body_GetLinearVelocity(s->id).x) : RN_BAD; }
int64_t rn_box2d_body_vy(int64_t body) { B2BodySlot *s = get_b2_body(body); return s ? from_float(b2Body_GetLinearVelocity(s->id).y) : RN_BAD; }

int64_t rn_box3d_world_create(int64_t gx, int64_t gy, int64_t gz) {
    if (!valid_scalar(gx) || !valid_scalar(gy) || !valid_scalar(gz)) return -1;
    uint32_t i; for (i = 0; i < RN_MAX_WORLDS && b3_worlds[i].active; ++i) {}
    if (i == RN_MAX_WORLDS) return -1;
    B3WorldSlot *slot = &b3_worlds[i]; if (!slot->generation) slot->generation = 1;
    b3WorldDef def = b3DefaultWorldDef(); def.gravity = (b3Vec3){to_float(gx), to_float(gy), to_float(gz)};
    slot->id = b3CreateWorld(&def); if (!b3World_IsValid(slot->id)) return -1;
    slot->active = 1; return (int64_t)make_handle(3, slot->generation, i);
}
int64_t rn_box3d_world_destroy(int64_t world) {
    uint32_t i; B3WorldSlot *slot = get_b3_world(world, &i); if (!slot) return -1;
    b3DestroyWorld(slot->id); slot->active = 0; bump_generation(&slot->generation);
    for (uint32_t n = 0; n < RN_MAX_BODIES; ++n) if (b3_bodies[n].active && b3_bodies[n].world_index == i) {
        b3_bodies[n].active = 0; bump_generation(&b3_bodies[n].generation);
    }
    return 0;
}
int64_t rn_box3d_world_set_gravity(int64_t world, int64_t gx, int64_t gy, int64_t gz) {
    B3WorldSlot *slot = get_b3_world(world, NULL);
    if (!slot || !valid_scalar(gx) || !valid_scalar(gy) || !valid_scalar(gz)) return -1;
    b3World_SetGravity(slot->id, (b3Vec3){to_float(gx), to_float(gy), to_float(gz)}); return 0;
}
int64_t rn_box3d_world_step(int64_t world, int64_t dt_us, int64_t substeps) {
    B3WorldSlot *slot = get_b3_world(world, NULL);
    if (!slot || !valid_step(dt_us, substeps)) return -1;
    b3World_Step(slot->id, (float)((double)dt_us / 1000000.0), (int)substeps); return 0;
}
int64_t rn_box3d_body_create(int64_t world, int64_t type, int64_t x, int64_t y, int64_t z) {
    uint32_t wi; B3WorldSlot *w = get_b3_world(world, &wi);
    if (!w || !valid_body_type(type) || !valid_scalar(x) || !valid_scalar(y) || !valid_scalar(z)) return -1;
    uint32_t i; for (i = 0; i < RN_MAX_BODIES && b3_bodies[i].active; ++i) {}
    if (i == RN_MAX_BODIES) return -1;
    B3BodySlot *slot = &b3_bodies[i]; if (!slot->generation) slot->generation = 1;
    b3BodyDef def = b3DefaultBodyDef(); def.type = (b3BodyType)type; def.position = (b3Pos){to_float(x), to_float(y), to_float(z)};
    slot->id = b3CreateBody(w->id, &def); if (!b3Body_IsValid(slot->id)) return -1;
    slot->world_index = wi; slot->active = 1; return (int64_t)make_handle(4, slot->generation, i);
}
int64_t rn_box3d_body_add_box(int64_t body, int64_t hx, int64_t hy, int64_t hz, int64_t density, int64_t friction) {
    B3BodySlot *slot = get_b3_body(body);
    if (!slot || hx <= 0 || hy <= 0 || hz <= 0 || !valid_scalar(hx) || !valid_scalar(hy) || !valid_scalar(hz) || !valid_material(density, friction)) return -1;
    b3ShapeDef def = b3DefaultShapeDef(); def.density = to_float(density); def.baseMaterial.friction = to_float(friction);
    b3BoxHull box = b3MakeBoxHull(to_float(hx), to_float(hy), to_float(hz));
    b3ShapeId id = b3CreateHullShape(slot->id, &def, &box.base);
    return b3Shape_IsValid(id) ? 0 : -1;
}
int64_t rn_box3d_body_add_sphere(int64_t body, int64_t radius, int64_t density, int64_t friction) {
    B3BodySlot *slot = get_b3_body(body);
    if (!slot || radius <= 0 || !valid_scalar(radius) || !valid_material(density, friction)) return -1;
    b3ShapeDef def = b3DefaultShapeDef(); def.density = to_float(density); def.baseMaterial.friction = to_float(friction);
    b3Sphere sphere = {{0.0f, 0.0f, 0.0f}, to_float(radius)};
    b3ShapeId id = b3CreateSphereShape(slot->id, &def, &sphere);
    return b3Shape_IsValid(id) ? 0 : -1;
}
int64_t rn_box3d_body_destroy(int64_t body) {
    B3BodySlot *slot = get_b3_body(body); if (!slot) return -1;
    b3DestroyBody(slot->id); slot->active = 0; bump_generation(&slot->generation); return 0;
}
int64_t rn_box3d_body_set_type(int64_t body, int64_t type) {
    B3BodySlot *slot = get_b3_body(body); if (!slot || !valid_body_type(type)) return -1;
    b3Body_SetType(slot->id, (b3BodyType)type); return 0;
}
int64_t rn_box3d_body_set_velocity(int64_t body, int64_t vx, int64_t vy, int64_t vz) {
    B3BodySlot *slot = get_b3_body(body); if (!slot || !valid_scalar(vx) || !valid_scalar(vy) || !valid_scalar(vz)) return -1;
    b3Body_SetLinearVelocity(slot->id, (b3Vec3){to_float(vx), to_float(vy), to_float(vz)}); return 0;
}
int64_t rn_box3d_body_apply_force(int64_t body, int64_t fx, int64_t fy, int64_t fz) {
    B3BodySlot *slot = get_b3_body(body); if (!slot || !valid_scalar(fx) || !valid_scalar(fy) || !valid_scalar(fz)) return -1;
    b3Body_ApplyForceToCenter(slot->id, (b3Vec3){to_float(fx), to_float(fy), to_float(fz)}, true); return 0;
}
int64_t rn_box3d_body_x(int64_t body) { B3BodySlot *s = get_b3_body(body); return s ? from_float((float)b3Body_GetPosition(s->id).x) : RN_BAD; }
int64_t rn_box3d_body_y(int64_t body) { B3BodySlot *s = get_b3_body(body); return s ? from_float((float)b3Body_GetPosition(s->id).y) : RN_BAD; }
int64_t rn_box3d_body_z(int64_t body) { B3BodySlot *s = get_b3_body(body); return s ? from_float((float)b3Body_GetPosition(s->id).z) : RN_BAD; }
int64_t rn_box3d_body_vx(int64_t body) { B3BodySlot *s = get_b3_body(body); return s ? from_float(b3Body_GetLinearVelocity(s->id).x) : RN_BAD; }
int64_t rn_box3d_body_vy(int64_t body) { B3BodySlot *s = get_b3_body(body); return s ? from_float(b3Body_GetLinearVelocity(s->id).y) : RN_BAD; }
int64_t rn_box3d_body_vz(int64_t body) { B3BodySlot *s = get_b3_body(body); return s ? from_float(b3Body_GetLinearVelocity(s->id).z) : RN_BAD; }
