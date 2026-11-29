#ifndef RAN_PHYSICS_BRIDGE_H
#define RAN_PHYSICS_BRIDGE_H
#include <stdint.h>
#if defined(_WIN32)
#define RAN_PHYSICS_API __declspec(dllexport)
#else
#define RAN_PHYSICS_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif

/* All positions, lengths, velocities, forces and gravity are fixed-point
   thousandths. World step duration is microseconds. Handles are int64 IDs. */
RAN_PHYSICS_API int64_t rn_box2d_world_create(int64_t gx, int64_t gy);
RAN_PHYSICS_API int64_t rn_box2d_world_destroy(int64_t world);
RAN_PHYSICS_API int64_t rn_box2d_world_set_gravity(int64_t world, int64_t gx, int64_t gy);
RAN_PHYSICS_API int64_t rn_box2d_world_step(int64_t world, int64_t dt_us, int64_t substeps);
RAN_PHYSICS_API int64_t rn_box2d_body_create(int64_t world, int64_t type, int64_t x, int64_t y);
RAN_PHYSICS_API int64_t rn_box2d_body_add_box(int64_t body, int64_t half_w, int64_t half_h, int64_t density, int64_t friction);
RAN_PHYSICS_API int64_t rn_box2d_body_add_circle(int64_t body, int64_t radius, int64_t density, int64_t friction);
RAN_PHYSICS_API int64_t rn_box2d_body_destroy(int64_t body);
RAN_PHYSICS_API int64_t rn_box2d_body_set_type(int64_t body, int64_t type);
RAN_PHYSICS_API int64_t rn_box2d_body_set_velocity(int64_t body, int64_t vx, int64_t vy);
RAN_PHYSICS_API int64_t rn_box2d_body_apply_force(int64_t body, int64_t fx, int64_t fy);
RAN_PHYSICS_API int64_t rn_box2d_body_x(int64_t body);
RAN_PHYSICS_API int64_t rn_box2d_body_y(int64_t body);
RAN_PHYSICS_API int64_t rn_box2d_body_vx(int64_t body);
RAN_PHYSICS_API int64_t rn_box2d_body_vy(int64_t body);

RAN_PHYSICS_API int64_t rn_box3d_world_create(int64_t gx, int64_t gy, int64_t gz);
RAN_PHYSICS_API int64_t rn_box3d_world_destroy(int64_t world);
RAN_PHYSICS_API int64_t rn_box3d_world_set_gravity(int64_t world, int64_t gx, int64_t gy, int64_t gz);
RAN_PHYSICS_API int64_t rn_box3d_world_step(int64_t world, int64_t dt_us, int64_t substeps);
RAN_PHYSICS_API int64_t rn_box3d_body_create(int64_t world, int64_t type, int64_t x, int64_t y, int64_t z);
RAN_PHYSICS_API int64_t rn_box3d_body_add_box(int64_t body, int64_t half_w, int64_t half_h, int64_t half_d, int64_t density, int64_t friction);
RAN_PHYSICS_API int64_t rn_box3d_body_add_sphere(int64_t body, int64_t radius, int64_t density, int64_t friction);
RAN_PHYSICS_API int64_t rn_box3d_body_destroy(int64_t body);
RAN_PHYSICS_API int64_t rn_box3d_body_set_type(int64_t body, int64_t type);
RAN_PHYSICS_API int64_t rn_box3d_body_set_velocity(int64_t body, int64_t vx, int64_t vy, int64_t vz);
RAN_PHYSICS_API int64_t rn_box3d_body_apply_force(int64_t body, int64_t fx, int64_t fy, int64_t fz);
RAN_PHYSICS_API int64_t rn_box3d_body_x(int64_t body);
RAN_PHYSICS_API int64_t rn_box3d_body_y(int64_t body);
RAN_PHYSICS_API int64_t rn_box3d_body_z(int64_t body);
RAN_PHYSICS_API int64_t rn_box3d_body_vx(int64_t body);
RAN_PHYSICS_API int64_t rn_box3d_body_vy(int64_t body);
RAN_PHYSICS_API int64_t rn_box3d_body_vz(int64_t body);

#ifdef __cplusplus
}
#endif
#endif
