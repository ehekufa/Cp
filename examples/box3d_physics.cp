// Uses the real Box3D engine through the native C bridge.
// Coordinates, sizes, velocities, forces and gravity use 1/1000 units.
import "box3d";

fn main() {
    let mut world = Box3DWorld { id: box3d_world_create(0, -9800, 0) };
    let floor = box3d_body_create(world.id, BOX3D_STATIC, 0, 0, 0);
    box3d_body_add_box(floor, 5000, 500, 5000, 0, 600);

    let ball = box3d_body_create(world.id, BOX3D_DYNAMIC, 0, 4000, 0);
    box3d_body_add_sphere(ball, 500, 1000, 300);

    let mut frame = 0;
    while (frame < 120) {
        box3d_world_step(world.id, 16667, 4);
        frame = frame + 1;
    }

    print(box3d_body_x(ball));
    print(box3d_body_y(ball));
    print(box3d_body_z(ball));
    print(box3d_world_destroy(world.id));
}
