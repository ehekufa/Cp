<p align="center"><img src="Icon.png" alt="Ran" width="180" /></p>

# Ran (ranlang) 1.0.0 — RnH26NY New Year Edition

**Ran (ranlang)** — my open-source programming language with `.rn` source files, `.rh` headers, the `rn` CLI, a Rust frontend, and a C++/C11 backend. It supports `fn main()`, recursive functions, `let`/`let mut`, loops, nested `struct`s, `enum`/`match`, block-scoped `defer`, hybrid memory management (`Arc` and manual allocation), basic multithreading, FFI, and standard modules (`json`, `fs`, `math`, `time`).

> **Why Ran?** The language is named after **Rán**, the Norse goddess of water and the sea.

## Language
English | [Русский](README.ru.md)

## 3D Demo

<p align="center">
  <img src="assets/demo/cube_demo.gif" alt="Ran 3D Cube Demo" width="560" />
</p>

## How to build

```sh
cargo test
cargo run -- new my_game              # scaffold a 2D game (--template game|3d|cli)
cargo run -- check examples/reef_runner.rn
cargo run -- run --check-leaks examples/backend_language_features.rn
cargo run -- build examples/hello.rn -o hello
./hello
# One-command Android APK build (requires Android SDK + NDK):
cargo run -- build my_game --android -o my_game.apk
```

It comes with 2D (`pixel_rect`) and 3D (`scene3d`/`box3d`/`camera3d`) rendering + audio and keyboard/joystick controls via the Raylib desktop host (`desktop/raylib_host.c`), Box2D/Box3D physics, a C11 GUI library, and Android support (JNI + OpenGL ES 3.0). Direct & mutual recursion, nested structs, unit and tagged payload `enum`/`match` (statements and expressions), LIFO block-scoped `defer`, source `line:col` + caret error snippets, and opt-in manual array leak detection (`--check-leaks` / `RAN_CHECK_LEAKS=1`) work across the interpreter and C11 backend. Try the complete showcase 2D game in `examples/reef_runner.rn` (`test/reef_runner.rn` in the Android catalog)! Still in active development!

[Singularity](docs/singularity.md) is the build driver behind `rn`. Use `--backend native` for strict Linux x86-64 assembly, `--backend c` for C11, or `emit-asm` to inspect the assembly. The Android path delegates packaging to Gradle in GitHub Actions.

## Self-hosting the Ran core

The [restricted bootstrap compiler](docs/bootstrap.md) is written in Ran. `bash tools/bootstrap-check.sh` builds it with `rn` once, then checks that the resulting compiler rebuilds itself and emits byte-identical C11 across stages without `rn`, Rust or the C++ generator. This is not yet self-hosting of the full language.

The CLI can use the [lexer](compiler/lexer.rn), [expression and statement parser](compiler/parser.rn), and [function-header and block parser](compiler/declarations.rn) written in Ran:

```sh
cargo run -- check compiler/declarations.rn --ran-parser
cargo run -- run examples/ffi_strlen.rn --ran-parser  # 7, via C strlen
```

`--ran-parser` also enables the Ran lexer; `--ran-lexer` enables only the lexer. Both flags work with `emit-c` and desktop `build`. Ran parses function signatures, `struct`/`enum` declaration bodies, struct literals, `match` expressions and patterns, block boundaries, `let`, assignment right-hand sides, `print`, `free`, `return`, `if`/`while` conditions, `for` headers, and standalone function calls. Rust still bootstraps the frontend, parses the remaining syntax, and performs type checking and code generation. It remains the default frontend and is still used on Android. The [text and byte-buffer APIs](docs/stdlib-text.md) work in the interpreter and C11; [the demo emitter](examples/bootstrap_text.rn) writes a small C program without repeated string concatenation.

## Where can I download?
You can download the completed builds and APKs in the [Releases](https://github.com/ehekufa/ranlang/releases).

## VS Code Extension (`.rn` / `.rh`)
Syntax highlighting, 26 code snippets, bracket/folding configuration, and the optional **Ran Deep Sea** color theme live in [`editors/vscode`](editors/vscode/README.md):

```sh
python3 editors/vscode/scripts/package-vsix.py
code --install-extension editors/vscode/ran-lang-1.0.0.vsix
```

## 🤖 Development Note
This project was built using an AI-assisted workflow. I designed the language architecture, runtime integration (Raylib, Box2D/Box3D, Android OpenGL ES), and overall direction, using LLMs as a coding partner to accelerate implementation and prototyping. Feedback, bug reports, and PRs are very welcome!

## Code Example

```c
// Standalone turn-based Snake game in Ran; board, movement, and collisions are all in this file.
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
    label("SNAKE · RAN");
    label("Each press moves one step. Collect food and avoid crashing.");
    let mut moved = false;
    if (button("snake_up", "↑ Up")) {
        if (direction_y != 1) { direction_x = 0; direction_y = -1; moved = true; }
    }
    if (button("snake_left", "← Left")) {
        if (direction_x != 1) { direction_x = -1; direction_y = 0; moved = true; }
    }
    if (button("snake_down", "↓ Down")) {
        if (direction_y != -1) { direction_x = 0; direction_y = 1; moved = true; }
    }
    if (button("snake_right", "Right →")) {
        if (direction_x != -1) { direction_x = 1; direction_y = 0; moved = true; }
    }
    if (button("snake_restart", "Restart")) { reset_game(); moved = false; }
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
    print("Score:");
    print(score);
    if (!alive) { print("Game over — press \"Restart\"."); }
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



