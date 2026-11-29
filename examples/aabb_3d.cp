import "box3d";


fn main() {
    scene3d(16, 16, 16);
    let mut hero = Box3D { x: 1, y: 4, z: 2, w: 2, h: 2, d: 2 };
    let wall = Box3D { x: 5, y: 0, z: 0, w: 2, h: 16, d: 16 };
    let floor = Box3D { x: 0, y: 8, z: 0, w: 16, h: 2, d: 16 };
    let depth_wall = Box3D { x: 0, y: 0, z: 7, w: 16, h: 16, d: 2 };

    hero.x = box3d_move_x(
        hero.x, hero.y, hero.z, hero.w, hero.h, hero.d, 5,
        wall.x, wall.y, wall.z, wall.w, wall.h, wall.d
    );
    hero.y = box3d_move_y(
        hero.x, hero.y, hero.z, hero.w, hero.h, hero.d, 5,
        floor.x, floor.y, floor.z, floor.w, floor.h, floor.d
    );
    hero.z = box3d_move_z(
        hero.x, hero.y, hero.z, hero.w, hero.h, hero.d, 5,
        depth_wall.x, depth_wall.y, depth_wall.z, depth_wall.w, depth_wall.h, depth_wall.d
    );

    print(hero.x); // 3: stops at the X wall
    print(hero.y); // 6: stops above the floor
    print(hero.z); // 5: stops before the depth wall
    print(box3d_overlaps(
        hero.x, hero.y, hero.z, hero.w, hero.h, hero.d,
        wall.x, wall.y, wall.z, wall.w, wall.h, wall.d
    ));
    box3d_draw(hero.x, hero.y, hero.z, hero.w, hero.h, hero.d, 0x00ff00);
    box3d_draw(wall.x, wall.y, wall.z, wall.w, wall.h, wall.d, 0x888888);
    box3d_draw(floor.x, floor.y, floor.z, floor.w, floor.h, floor.d, 0x888888);
    box3d_draw(depth_wall.x, depth_wall.y, depth_wall.z, depth_wall.w, depth_wall.h, depth_wall.d, 0x888888);
}
