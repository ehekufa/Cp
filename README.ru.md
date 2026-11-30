<p align="center"><img src="Icon.png" alt="Ran" width="180" /></p>

# Ran (ranlang) 1.0.0 — RnH26NY New Year Edition

**Ran (ranlang)** — мой опенсорс язык программирования с файлами `.rn`, заголовками `.rh`, CLI `rn`, компилятором на Rust и бэкендом на C++/C11. Поддерживает `fn main()`, рекурсивные функции, `let`/`let mut`, циклы, вложенные структуры `struct`, `enum`/`match`, блочный `defer`, работу с памятью (`Arc`, ручное выделение), базовую многопоточность, FFI и стандартные модули (`json`, `fs`, `math`, `time`).

> **Почему Ran?** Язык назван в честь **Ран (Rán)** — скандинавской богини воды и моря.

## Язык
Русский | [English](README.md)

## 3D-демо

<p align="center">
  <img src="assets/demo/cube_demo.gif" alt="Ran 3D Cube Demo" width="560" />
</p>

## Как собрать

```sh
cargo test
cargo run -- new my_game              # создать шаблон проекта (--template game|3d|cli)
cargo run -- check examples/reef_runner.rn
cargo run -- run --check-leaks examples/backend_language_features.rn
cargo run -- build examples/hello.rn -o hello
./hello
# Сборка Android APK одной командой (требуется Android SDK + NDK):
cargo run -- build my_game --android -o my_game.apk
```

В комплекте есть 2D (`pixel_rect`) и 3D (`scene3d`/`box3d`/`camera3d`) рендер + звук и управление с клавиатуры/джойстика через Raylib desktop host (`desktop/raylib_host.c`), физика Box2D/Box3D, GUI-библиотека на C11 и поддержка Android (JNI + OpenGL ES 3.0). Прямая и взаимная рекурсия, вложенные структуры, `enum`/`match` (как простые, так и с полями, в выражениях и инструкциях), блочный LIFO-`defer`, точные ошибки с номером `строка:столбец` и сниппетом кода, а также отладочная проверка утечек `alloc_array` (`--check-leaks` / `RAN_CHECK_LEAKS=1`) работают и в интерпретаторе, и в C11-бэкенде. Полная демонстрационная 2D-игра с меню, анимацией, физикой AABB и звуком — `examples/reef_runner.rn` (и `test/reef_runner.rn` в каталоге Android)! Проект в активной разработке!

[Singularity](docs/singularity.md) — компилятор и драйвер сборки за командой `rn`. `--backend native` требует нативный режим Linux x86-64, `--backend c` выбирает C11, а `emit-asm` сохраняет ассемблер. В GitHub Actions сборка APK запускает Gradle через этот же драйвер.

## Первый шаг к компилятору на Ran

[Загрузочный компилятор ядра](docs/bootstrap.md) написан на Ran. `bash tools/bootstrap-check.sh` один раз собирает его через `rn`, а затем проверяет, что следующие стадии пересобирают себя без `rn`, Rust и C++-генератора и выдают побайтно одинаковый C11. Это самохостинг ограниченного ядра, а не всего языка.

[Лексер](compiler/lexer.rn), [парсер выражений и простых инструкций](compiler/parser.rn) и [разбор заголовков функций и границ блоков](compiler/declarations.rn) уже написаны на Ran и подключены к CLI:

```sh
cargo run -- check compiler/declarations.rn --ran-parser
cargo run -- run examples/ffi_strlen.rn --ran-parser  # 7, вызов strlen из C
```

`--ran-parser` включает и новый лексер. Чтобы включить только лексер, используй `--ran-lexer`. Оба флага работают с `emit-c` и настольным `build`. Ran разбирает сигнатуры функций, тела объявлений `struct`/`enum`, литералы структур, выражения и шаблоны `match`, границы блоков, `let`, правую часть присваиваний, `print`, `free`, `return`, условия `if`/`while`, заголовки `for` и отдельные вызовы функций. Rust пока запускает эти компоненты, разбирает оставшийся синтаксис, проверяет типы и генерирует код. По умолчанию и на Android фронтенд остаётся на Rust. Подготовили [байтовые буферы и файловый ввод-вывод](docs/stdlib-text.md) для интерпретатора и C11. [Пример эмиттера](examples/bootstrap_text.rn) пишет небольшой `.c` без повторной конкатенации строк. Подробнее — в [плане перехода](docs/zig-odin-direction.md).

## Где скачать?
Скачать готовые сборки и APK можно в разделе [Releases](https://github.com/ehekufa/ranlang/releases).

## Плагин для VS Code (`.rn` / `.rh`)
Подсветка синтаксиса, 26 сниппетов, автозакрытие скобок/фолдинг и опциональная цветовая тема **Ran Deep Sea** находятся в [`editors/vscode`](editors/vscode/README.md):

```sh
python3 editors/vscode/scripts/package-vsix.py
code --install-extension editors/vscode/ran-lang-1.0.0.vsix
```

## 🤖 О разработке
Проект создан в формате AI-assisted разработки: я отвечал за архитектуру языка, связку модулей (Raylib, физика, сборка под Android) и общую концепцию, а нейросети использовал как инструмент для ускорения написания кода и прототипирования. Буду рад конструктивной критике, баг-репортам и пул-реквестам!

## пример кода! 
```c
// Самостоятельная пошаговая «Змейка» на Ran; поле, движение и столкновения — в этом файле.
let mut body_x =;
let mut body_y =;
let mut length = 3;
let mut direction_x = 1;
let mut direction_y = 0;
let mut food_x = 6;
let mut food_y = 4;
let mut score = 0;
let mut alive = true;
let board_size = 8;

fn reset_game() {
    body_x[0] = 4;
    body_x[1] = 3;
    body_x[2] = 2;
    body_y[0] = 4;
    body_y[1] = 4;
    body_y[2] = 4;
    length = 3;
    direction_x = 1;
    direction_y = 0;
    food_x = 6;
    food_y = 4;
    score = 0;
    alive = true;
}

fn place_food() {
    food_x = food_x + 3;
    if (food_x >= board_size) { food_x = food_x - board_size; }
    food_y = food_y + 5;
    if (food_y >= board_size) { food_y = food_y - board_size; }
    let mut occupied = true;
    let mut tries = 0;
    while (occupied && tries < board_size * board_size) {
        occupied = false;
        let mut part = 0;
        while (part < length) {
            if (body_x[part] == food_x && body_y[part] == food_y) { occupied = true; }
            part = part + 1;
        }
        if (occupied) {
            food_x = food_x + 1;
            if (food_x >= board_size) {
                food_x = 0;
                food_y = food_y + 1;
                if (food_y >= board_size) { food_y = 0; }
            }
        }
        tries = tries + 1;
    }
    if (occupied) { alive = false; }
}

fn main() {
    label("ЗМЕЙКА · RAN");
    label("Каждое нажатие делает один шаг. Собирай еду и не врезайся.");
    let mut moved = false;
    if (button("snake_up", "↑ Вверх")) {
        if (direction_y != 1) { direction_x = 0; direction_y = -1; moved = true; }
    }
    if (button("snake_left", "← Влево")) {
        if (direction_x != 1) { direction_x = -1; direction_y = 0; moved = true; }
    }
    if (button("snake_down", "↓ Вниз")) {
        if (direction_y != -1) { direction_x = 0; direction_y = 1; moved = true; }
    }
    if (button("snake_right", "Вправо →")) {
        if (direction_x != -1) { direction_x = 1; direction_y = 0; moved = true; }
    }
    if (button("snake_restart", "Начать заново")) { reset_game(); moved = false; }
    if (moved && alive) {
        let next_x = body_x[0] + direction_x;
        let next_y = body_y[0] + direction_y;
        if (next_x < 0 || next_x >= board_size || next_y < 0 || next_y >= board_size) {
            alive = false;
        } else {
            let mut hit = false;
            let mut part = 0;
            while (part < length) {
                if (body_x[part] == next_x && body_y[part] == next_y) { hit = true; }
                part = part + 1;
            }
            if (hit) { alive = false; }
            if (alive) {
                let ate = next_x == food_x && next_y == food_y;
                if (ate && length < board_size * board_size) { length = length + 1; }
                let mut tail = length - 1;
                while (tail > 0) {
                    body_x[tail] = body_x[tail - 1];
                    body_y[tail] = body_y[tail - 1];
                    tail = tail - 1;
                }
                body_x[0] = next_x;
                body_y[0] = next_y;
                if (ate) {
                    score = score + 1;
                    if (length >= board_size * board_size) { alive = false; }
                    else { place_food(); }
                }
            }
        }
    }
    print("Очки:");
    print(score);
    if (!alive) { print("Игра окончена — нажми «Начать заново»."); }
    let mut row = 0;
    while (row < board_size) {
        let mut line = "";
        let mut column = 0;
        while (column < board_size) {
            let mut tile = "· ";
            if (food_x == column && food_y == row) { tile = "● "; }
            let mut part = length - 1;
            while (part >= 0) {
                if (body_x[part] == column && body_y[part] == row) {
                    if (part == 0) { tile = "◆ "; }
                    else { tile = "■ "; }
                }
                part = part - 1;
            }
            line = line + tile;
            column = column + 1;
        }
        print(line);
        row = row + 1;
    }
}
```
