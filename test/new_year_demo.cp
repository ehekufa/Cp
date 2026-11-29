import "include/new_year.hp";

fn main() {
    tree_set_pos(90, 100);
    tree_set_size(220, 360);
    tree_set_tiers(4);
    tree_set_style(true, true);
    tree_set_lights(24, "blink");
    tree_draw();
    snow_config(72, 90);
    snow_draw();
}
