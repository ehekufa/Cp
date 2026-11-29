// Uses the real Box2D engine through the native C bridge.
// Coordinates, sizes, velocities, forces and gravity use 1/1000 units.
import "box2d";

fn main() {
    let mut world = Box2DWorld { id: box2d_world_create(0, -9800) };
    let floor = box2d_body_create(world.id, BOX2D_STATIC, 0, 0);
    box2d_body_add_box(floor, 5000, 500, 0, 600);

    let ball = box2d_body_create(world.id, BOX2D_DYNAMIC, 0, 4000);
    box2d_body_add_circle(ball, 500, 1000, 300);

    let mut frame = 0;
    while (frame < 120) {
        box2d_world_step(world.id, 16667, 4);
        frame = frame + 1;
    }

    print(box2d_body_x(ball));
    print(box2d_body_y(ball));
    print(box2d_world_destroy(world.id));
}
