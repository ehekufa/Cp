import "box2d";


fn main() {
    let mut player = Box2D { x: 0, y: 2, w: 2, h: 2 };
    let wall = Box2D { x: 4, y: 0, w: 2, h: 8 };
    let floor = Box2D { x: 0, y: 6, w: 8, h: 2 };

    // Move toward the wall and floor; each axis clamps at the obstacle edge.
    player.x = box2d_move_x(
        player.x, player.y, player.w, player.h, 5,
        wall.x, wall.y, wall.w, wall.h
    );
    player.y = box2d_move_y(
        player.x, player.y, player.w, player.h, 8,
        floor.x, floor.y, floor.w, floor.h
    );

    print(player.x); // 2: player stops just before the wall
    print(player.y); // 4: player stops just above the floor
    if (box2d_overlaps(player.x, player.y, player.w, player.h,
                        wall.x, wall.y, wall.w, wall.h)) {
        print("overlap");
    } else {
        print("clear");
    }

    box2d_draw(player.x, player.y, player.w, player.h, 0x00ff00);
    box2d_draw(wall.x, wall.y, wall.w, wall.h, 0x888888);
    box2d_draw(floor.x, floor.y, floor.w, floor.h, 0x888888);
}
