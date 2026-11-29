// Capsule Clash: two capsule fighters duel in a compact 3D arena.
// Joystick X/Y use normalized screen coordinates (0..1000); Size is a diameter in dp.
let mut player_x = 3;
let mut player_z = 5;
let mut enemy_x = 14;
let mut enemy_z = 5;
let mut player_hp = 3;
let mut enemy_hp = 3;
let mut score = 0;
let mut move_x = 0;
let mut move_y = 0;
let mut aim_x = 100;
let mut aim_y = 0;
let mut shot_active = false;
let mut shot_x = 0;
let mut shot_z = 0;
let mut shot_dx = 1;
let mut shot_dz = 0;
let mut ticks = 0;
let mut arena_w = 18;
let mut arena_d = 12;

fn reset_round() {
    player_x = 3; player_z = 5; enemy_x = 14; enemy_z = 5;
    player_hp = 3; enemy_hp = 3; shot_active = false;
}

fn main() {
    if (joystick_active("move")) {
        let current_move_x = joystick_x("move");
        let current_move_y = joystick_y("move");
        // A quick thumb flick moves immediately; holding keeps repeating on tick().
        if (current_move_x > 35 && move_x <= 35 && player_x < arena_w - 2) { player_x = player_x + 1; }
        if (current_move_x < -35 && move_x >= -35 && player_x > 0) { player_x = player_x - 1; }
        if (current_move_y > 35 && move_y <= 35 && player_z > 0) { player_z = player_z - 1; }
        if (current_move_y < -35 && move_y >= -35 && player_z < arena_d - 1) { player_z = player_z + 1; }
        move_x = current_move_x;
        move_y = current_move_y;
    }
    if (!joystick_active("move")) { move_x = 0; move_y = 0; }
    if (joystick_active("aim")) {
        aim_x = joystick_x("aim");
        aim_y = joystick_y("aim");
    }

    if (button("fire", "FIRE")) {
        shot_active = true; shot_x = player_x; shot_z = player_z;
        if (aim_x > 30) { shot_dx = 1; shot_dz = 0; }
        if (aim_x < -30) { shot_dx = -1; shot_dz = 0; }
        if (aim_y > 30) { shot_dx = 0; shot_dz = -1; }
        if (aim_y < -30) { shot_dx = 0; shot_dz = 1; }
        if (aim_x > -30 && aim_x < 30 && aim_y > -30 && aim_y < 30) {
            if (enemy_x >= player_x) { shot_dx = 1; shot_dz = 0; }
            else { shot_dx = -1; shot_dz = 0; }
        }
    }
    if (button("restart", "NEW ROUND")) { reset_round(); }

    if (tick()) {
        ticks = ticks + 1;
        if (move_x > 35 && player_x < arena_w - 2) { player_x = player_x + 1; }
        if (move_x < -35 && player_x > 0) { player_x = player_x - 1; }
        if (move_y > 35 && player_z > 0) { player_z = player_z - 1; }
        if (move_y < -35 && player_z < arena_d - 1) { player_z = player_z + 1; }

        if (enemy_x < player_x) { enemy_x = enemy_x + 1; }
        if (enemy_x > player_x) { enemy_x = enemy_x - 1; }
        if (enemy_z < player_z) { enemy_z = enemy_z + 1; }
        if (enemy_z > player_z) { enemy_z = enemy_z - 1; }
        if (shot_active) {
            shot_x = shot_x + shot_dx; shot_z = shot_z + shot_dz;
            let mut hit = false;
            if (shot_z == enemy_z && shot_x >= enemy_x - 1 && shot_x <= enemy_x + 1) { hit = true; }
            if (shot_x == enemy_x && shot_z >= enemy_z - 1 && shot_z <= enemy_z + 1) { hit = true; }
            if (hit) {
                enemy_hp = enemy_hp - 1; shot_active = false;
                if (enemy_hp <= 0) { score = score + 1; enemy_x = 14; enemy_z = 5; enemy_hp = 3; }
            }
            if (shot_x < 0 || shot_x >= arena_w || shot_z < 0 || shot_z >= arena_d) { shot_active = false; }
        }
        if (player_x == enemy_x && player_z == enemy_z) {
            player_hp = player_hp - 1; enemy_x = 14; enemy_z = 5;
            if (player_hp <= 0) { reset_round(); score = 0; }
        }
    }

    label("CAPSULE CLASH · twin-stick arena");
    print("Score:"); print(score); print("Player HP:"); print(player_hp); print("Rival HP:"); print(enemy_hp);
    label("Blue capsule: move joystick · right joystick: aim · FIRE to shoot");
    scene3d(arena_w, 2, arena_d);
    // Low arena deck and bright boundary markers.
    box3d(0, 0, 0, arena_w, 1, arena_d, 0x192538);
    box3d(0, 1, 0, arena_w, 1, 1, 0x42607a);
    box3d(0, 1, arena_d - 1, arena_w, 1, 1, 0x42607a);
    box3d(0, 1, 1, 1, 1, arena_d - 2, 0x42607a);
    box3d(arena_w - 1, 1, 1, 1, 1, arena_d - 2, 0x42607a);
    // Capsule bodies are a long core plus a luminous front cap.
    box3d(player_x, 1, player_z, 2, 1, 1, 0x29a8ff);
    box3d(player_x + 1, 1, player_z, 1, 1, 1, 0xa8e6ff);
    box3d(enemy_x, 1, enemy_z, 2, 1, 1, 0xff4f70);
    box3d(enemy_x, 1, enemy_z, 1, 1, 1, 0xffb0a0);
    if (shot_active) { box3d(shot_x, 1, shot_z, 1, 1, 1, 0xffdf71); }
    Joystick(160, 600, 112, "move");
    Joystick(840, 600, 112, "aim");
}
