// Пример Android media API: координаты и размеры image задаются в dp.
fn main() {
    label("Ресурсы: изображение и звук");
    image("assets/demo/scene.png", 16, 96, 320, 180);
    if (button("media_click", "Звук-клик")) {
        play_sound("assets/demo/click.wav");
    }
    if (button("media_music", "Фоновая музыка")) {
        play_music("assets/demo/ambient.wav");
    }
    if (button("media_stop", "Остановить музыку")) {
        stop_music();
    }
}
