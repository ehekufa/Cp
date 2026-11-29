// 3D Snake: full 8×6×8 volume, six directions, persistent C+ state.
let mut sx = [3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
let mut sy = [2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
let mut sz = [3, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
let mut length = 3;
let mut dx = 1;
let mut dy = 0;
let mut dz = 0;
let mut food_x = 6;
let mut food_y = 2;
let mut food_z = 3;
let mut score = 0;
let mut alive = true;
let mut board_x = 8;
let mut board_y = 6;
let mut board_z = 8;

fn reset() {
    sx[0] = 3; sx[1] = 2; sx[2] = 1;
    sy[0] = 2; sy[1] = 2; sy[2] = 2;
    sz[0] = 3; sz[1] = 3; sz[2] = 3;
    length = 3; dx = 1; dy = 0; dz = 0;
    food_x = 6; food_y = 2; food_z = 3;
    score = 0; alive = true;
}

fn place_food() {
    food_x = food_x + 3;
    if (food_x >= board_x) { food_x = food_x - board_x; }
    food_z = food_z + 2;
    if (food_z >= board_z) { food_z = food_z - board_z; }
    let mut occupied = true;
    let mut tries = 0;
    while (occupied && tries < board_x * board_y * board_z) {
        occupied = false;
        let mut part = 0;
        while (part < length) {
            if (sx[part] == food_x && sy[part] == food_y && sz[part] == food_z) { occupied = true; }
            part = part + 1;
        }
        if (occupied) {
            food_x = food_x + 1;
            if (food_x >= board_x) {
                food_x = 0; food_z = food_z + 1;
                if (food_z >= board_z) { food_z = 0; food_y = food_y + 1; if (food_y >= board_y) { food_y = 0; } }
            }
        }
        tries = tries + 1;
    }
    if (occupied) { alive = false; }
}

fn main() {
    if (button("x_minus", "X −")) { if (dx != 1) { dx = -1; dy = 0; dz = 0; } }
    if (button("x_plus", "X +")) { if (dx != -1) { dx = 1; dy = 0; dz = 0; } }
    if (button("y_minus", "Y −")) { if (dy != 1) { dx = 0; dy = -1; dz = 0; } }
    if (button("y_plus", "Y +")) { if (dy != -1) { dx = 0; dy = 1; dz = 0; } }
    if (button("z_minus", "Z −")) { if (dz != 1) { dx = 0; dy = 0; dz = -1; } }
    if (button("z_plus", "Z +")) { if (dz != -1) { dx = 0; dy = 0; dz = 1; } }
    if (button("restart", "Restart")) { reset(); }

    if (tick()) {
        if (alive) {
        let nx = sx[0] + dx;
        let ny = sy[0] + dy;
        let nz = sz[0] + dz;
        if (nx < 0 || nx >= board_x || ny < 0 || ny >= board_y || nz < 0 || nz >= board_z) {
            alive = false;
        } else {
            let mut hit = false;
            let mut part = 0;
            while (part < length) {
                if (sx[part] == nx && sy[part] == ny && sz[part] == nz) { hit = true; }
                part = part + 1;
            }
            if (hit) { alive = false; }
            if (alive) {
                let ate = nx == food_x && ny == food_y && nz == food_z;
                if (ate && length < 64) { length = length + 1; }
                let mut tail = length - 1;
                while (tail > 0) {
                    sx[tail] = sx[tail - 1]; sy[tail] = sy[tail - 1]; sz[tail] = sz[tail - 1];
                    tail = tail - 1;
                }
                sx[0] = nx; sy[0] = ny; sz[0] = nz;
                if (ate) {
                    score = score + 1;
                    place_food();
                }
            }
        }
        }
    }

    label("3D SNAKE · six directions · volume 8 × 6 × 8");
    print("Score:"); print(score);
    if (!alive) { label("Game over — press Restart."); }
    scene3d(board_x, board_y, board_z);
    let mut part = length - 1;
    while (part >= 0) {
        let mut color = 0x35d07f;
        if (part == 0) { color = 0x8df5bb; }
        box3d(sx[part], sy[part], sz[part], 1, 1, 1, color);
        part = part - 1;
    }
    box3d(food_x, food_y, food_z, 1, 1, 1, 0xffb84d);
}
