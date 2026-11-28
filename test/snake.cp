fn main() {
    label("ЗМЕЙКА · C+ MINI DEMO");
    print("╔══════════╗");
    print("║..........║");
    print("║..●●●●>...║");
    print("║..........║");
    print("║.......◆..║");
    print("║..........║");
    print("╚══════════╝");
    let score = 4;
    print("Счёт:");
    print(score);
    print("Демо-сцена из test/snake.cp. Управление змейкой — следующий этап.");
    if (button("restart", "Перезапустить демо")) {
        print("Демо перезапущено.");
    }
}
