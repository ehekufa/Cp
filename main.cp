// C+ Mini FPS — компактная арена, вид от первого лица и преследующий противник.
// Левый джойстик: движение; правый: поворот камеры; кнопки: прыжок и выстрел.
let mut player_x = 3;
let mut player_z = 3;
let mut enemy_x = 12;
let mut enemy_z = 12;
let mut yaw = 0;
let mut look_x = 0;
let mut move_x = 0;
let mut move_y = 0;
let mut jumping = 0;
let mut player_hp = 3;
let mut score = 0;
let mut enemy_hp = 2;
let mut enemy_steps = 0;

fn main() {
    if (joystick_active("look")) {
        let current_look_x = joystick_x("look");
        if (current_look_x > look_x && current_look_x > 0) { yaw = yaw + current_look_x - look_x; }
        if (current_look_x < look_x && current_look_x < 0) { yaw = yaw + current_look_x - look_x; }
        look_x = current_look_x;
    } else { look_x = 0; }
    if (yaw >= 360) { yaw = yaw - 360; }
    if (yaw < 0) { yaw = yaw + 360; }

    if (joystick_active("move")) {
        move_x = joystick_x("move");
        move_y = joystick_y("move");
    } else { move_x = 0; move_y = 0; }

    if (button("jump", "JUMP")) { jumping = 2; }
    if (button("fire", "FIRE")) {
        let mut hit = false;
        if (yaw < 45 || yaw >= 315) {
            if (enemy_z > player_z && enemy_x >= player_x - 1 && enemy_x <= player_x + 1) { hit = true; }
        }
        if (yaw >= 45 && yaw < 135) {
            if (enemy_x > player_x && enemy_z >= player_z - 1 && enemy_z <= player_z + 1) { hit = true; }
        }
        if (yaw >= 135 && yaw < 225) {
            if (enemy_z < player_z && enemy_x >= player_x - 1 && enemy_x <= player_x + 1) { hit = true; }
        }
        if (yaw >= 225 && yaw < 315) {
            if (enemy_x < player_x && enemy_z >= player_z - 1 && enemy_z <= player_z + 1) { hit = true; }
        }
        if (hit) {
            enemy_hp = enemy_hp - 1;
            if (enemy_hp <= 0) { score = score + 1; enemy_x = 12; enemy_z = 12; enemy_hp = 2; }
        }
    }
    if (button("restart", "RESTART")) {
        player_x = 3; player_z = 3; enemy_x = 12; enemy_z = 12;
        player_hp = 3; enemy_hp = 2; score = 0; jumping = 0; enemy_steps = 0;
    }

    if (tick()) {
        // Forward/back and strafe are relative to the current camera heading.
        if (move_y > 30) {
            if (yaw >= 45 && yaw < 135 && player_x < 13) { player_x = player_x + 1; }
            if (yaw >= 135 && yaw < 225 && player_z > 2) { player_z = player_z - 1; }
            if (yaw >= 225 && yaw < 315 && player_x > 2) { player_x = player_x - 1; }
            if ((yaw < 45 || yaw >= 315) && player_z < 13) { player_z = player_z + 1; }
        }
        if (move_y < -30) {
            if (yaw >= 45 && yaw < 135 && player_x > 2) { player_x = player_x - 1; }
            if (yaw >= 135 && yaw < 225 && player_z < 13) { player_z = player_z + 1; }
            if (yaw >= 225 && yaw < 315 && player_x < 13) { player_x = player_x + 1; }
            if ((yaw < 45 || yaw >= 315) && player_z > 2) { player_z = player_z - 1; }
        }
        if (move_x > 30) {
            if (yaw >= 45 && yaw < 135 && player_z > 2) { player_z = player_z - 1; }
            if (yaw >= 135 && yaw < 225 && player_x > 2) { player_x = player_x - 1; }
            if (yaw >= 225 && yaw < 315 && player_z < 13) { player_z = player_z + 1; }
            if ((yaw < 45 || yaw >= 315) && player_x < 13) { player_x = player_x + 1; }
        }
        if (move_x < -30) {
            if (yaw >= 45 && yaw < 135 && player_z < 13) { player_z = player_z + 1; }
            if (yaw >= 135 && yaw < 225 && player_x < 13) { player_x = player_x + 1; }
            if (yaw >= 225 && yaw < 315 && player_z > 2) { player_z = player_z - 1; }
            if ((yaw < 45 || yaw >= 315) && player_x > 2) { player_x = player_x - 1; }
        }

        enemy_steps = enemy_steps + 1;
        if (enemy_steps >= 3) {
            enemy_steps = 0;
            if (enemy_x < player_x) { enemy_x = enemy_x + 1; }
            if (enemy_x > player_x) { enemy_x = enemy_x - 1; }
            if (enemy_z < player_z) { enemy_z = enemy_z + 1; }
            if (enemy_z > player_z) { enemy_z = enemy_z - 1; }
            if (enemy_x == player_x && enemy_z == player_z) {
                player_hp = player_hp - 1; enemy_x = 12; enemy_z = 12;
                if (player_hp <= 0) {
                    player_x = 3; player_z = 3; enemy_x = 12; enemy_z = 12;
                    player_hp = 3; score = 0;
                }
            }
        }
        if (jumping > 0) { jumping = jumping - 1; }
    }

    label("C+ MINI FPS · закрытая арена");
    label("Левый стик: движение · правый: обзор");
    print("Score:"); print(score); print("Здоровье:"); print(player_hp); print("Враг HP:"); print(enemy_hp); print("Поворот:"); print(yaw);
    scene3d(16, 5, 16);
    // Пол и четыре сплошные стены: границы не дают выйти за арену.
    box3d(0, 0, 0, 16, 1, 16, 0x172536);
    box3d(0, 1, 0, 16, 4, 1, 0x33536e);
    box3d(0, 1, 15, 16, 4, 1, 0x33536e);
    box3d(0, 1, 1, 1, 4, 14, 0x29465e);
    box3d(15, 1, 1, 1, 4, 14, 0x29465e);
    // Один яркий преследователь, видимый впереди по перспективе Raylib.
    box3d(enemy_x, 1, enemy_z, 1, 2, 1, 0xf24f68);
    box3d(enemy_x, 3, enemy_z, 1, 1, 1, 0xffb071);
    if (jumping > 0) { camera3d(player_x, 4, player_z, yaw); }
    else { camera3d(player_x, 2, player_z, yaw); }

    Joystick(150, 700, 112, "move");
    Joystick(850, 700, 104, "look");
}
