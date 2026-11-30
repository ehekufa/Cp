# Ran implementation roadmap

This is an implementation plan, not a claim that the features below already exist. The goal is a practical general-purpose language with a C/Rust-like syntax, a Java Android host, and a portable game API. Features will be added in vertical slices: syntax, type checking, runtime, CLI/Android integration, examples, and tests must land together.

## Product principles

- Do not grow the project by adding placeholder LOC. A feature counts as implemented only when it is documented, checked, runnable, and covered by tests.
- Put game rules and application behavior in `.rn` source. Java is a platform host and renderer/input adapter, not a place to hide individual games.
- Keep one language frontend and one documented core runtime for CLI and Android. Platform APIs are adapters behind a stable C ABI.
- Keep the language approachable: familiar braces, explicit types when useful, type inference for locals, actionable diagnostics, and a small standard library.
- Make unsafe/native interop explicit. Do not claim Rust's memory guarantees until ownership and lifetime checks actually enforce them.

## Singularity build driver

[Singularity](singularity.md) provides strict native Linux x86-64 assembly (including local `f64`), portable C11, and Android APK packaging through Gradle. Checked `i64` arithmetic and mapped import diagnostics are shared build goals; native Android codegen and a self-hosted compiler are still future work.

## Longer-term language direction

See [Ran: Zig and Odin influences](zig-odin-direction.md) for the proposed error and memory model, the narrow C boundary, and a staged path to self-hosting. The CLI has an opt-in Ran lexer (`--ran-lexer`). `--ran-parser` also uses Ran for expression trees, function headers, struct and enum bodies, struct literals, match expressions and patterns, block boundaries, simple statements, standalone calls, `if`/`while` conditions, and `for` headers; the default toolchain and FFI are unchanged.

## Ordered milestones

### 0. Reliable compiler foundation

- Split the current single-file Rust frontend into lexer, parser/AST, type checker, IR, interpreter, diagnostics, and CLI modules.
- Add source spans and line/column diagnostics; establish golden tests for valid and invalid programs.
- Keep current examples and `game("title", "path.rn")` project discovery working during the transition.
- Run `cargo fmt`, `cargo test`, CLI smoke tests, and Android build in CI for every compiler/runtime change.

**Exit criteria:** refactoring does not change existing behavior; tests run on all CI targets; errors point to source locations.

### 1. Useful imperative language core

Implement together in the frontend, interpreter, and portable compiler backend:

- `bool`, fixed-width signed/unsigned integers, floating-point numbers, and `char`/`String` types.
- `let` and `let mut`, assignment, lexical scopes, shadowing rules, and type inference.
- Unary operators, comparisons, boolean operators, and checked arithmetic behavior.
- `if`/`else`, `while`, `for`, `break`, and `continue`.
- Named functions, parameters, return types, return values, and recursion limits.
- Arrays/slices and basic `struct`/`enum` values once ownership and mutation rules are specified.

**Exit criteria:** examples include algorithms that cannot be expressed as straight-line `print` statements; CLI and Android produce the same results.

### 2. Everyday application runtime

- Standard library modules for strings, collections, math, time, random numbers, files, and command-line arguments.
- A consistent `Result`/error model and `Option`-style values; no silent failures.
- Testing runner, formatter/linter, package/project manifest, dependency lockfile, and editor-friendly diagnostics.
- Extend the explicit FFI boundary for C libraries with safe wrappers where possible. The narrow scalar FFI is implemented; the Box2D/Box3D `ran_physics` facade demonstrates a checked native wrapper. Broader ABI types, callbacks, and comprehensive platform acceptance tests remain future work; see [`ffi-design.md`](ffi-design.md).

**Exit criteria:** a small command-line application can be authored, tested, built, and distributed without editing Java or compiler internals.

### 3. Portable game runtime

Define a general game lifecycle, not a Snake-specific host implementation:

- Ran entry points for initialization, update/tick, rendering, and shutdown.
- Input events for keyboard, touch, and game controllers; deterministic time-step and pause/resume behavior.
- A renderer-neutral 2D API: canvas, colors, rectangles, sprites/textures, text, transforms, and asset loading.
- A test/headless renderer so game logic is testable without a device.
- Resource lifetime rules, frame budgets, error reporting, and a stable versioned C ABI.

**Exit criteria:** the exact same `.rn` game logic runs on CLI/headless tests and Android; Java only maps Android lifecycle/input/rendering to the generic runtime.

### 4. Games and Android product

- Rewrite the Snake example as real Ran logic using the standard collections, input, update, and drawing APIs. It must accept turns, move, eat, grow, detect collisions, score, pause, restart, and handle game-over.
- Add at least two distinct Ran games that exercise different APIs; do not duplicate one engine behind different labels.
- Keep the Android project menu derived from the root `main.rn`; show loading/runtime errors and support touch UI where relevant.
- Add assets, project packaging, and a simple authoring workflow for adding a `.rn` game to the menu.

**Exit criteria:** a user can build and play all sample games on Android; game behavior is implemented in `.rn`; automated tests cover game rules and the project menu.

## Current state

- Rust code is split into CLI (`src/main.rs`), lexer with `Span { line, col }` tracking (`src/lexer.rs`), frontend/parser/diagnostics and IR (`src/frontend.rs`), and interpreter with opt-in `alloc_array` leak checking (`src/runtime.rs`). Parser and lexer errors now report `строка L, столбец C` together with source snippets and `^` carets; native C11 binaries also enforce manual allocation leak detection when `RAN_CHECK_LEAKS=1` is set (matching `rn run --check-leaks`).
- CLI ergonomics now include `rn new <name> [--template game|3d|cli]` project scaffolding (generating `ran.toml`, `include/*.rh`, `main.rn`, and `README.md`) and `rn build <path> --android [-o app.apk]` driving Gradle's `prepareRanProjectAssets` with `-PranEntry` / `-PranProjectDir`.
- The compiler and C11 backend support `fn main`, direct and mutual recursion, `let`/`let mut`, `i64`/`f64`, booleans/logical operators, strings, `print`, `return`, `if`/`else if`/`else`, `while`, `for`/`break`/`continue`, nested `struct`s, unit and payload `enum`/`match` (statements and expressions), LIFO block-scoped `defer`, standard modules (`json`, `fs`, `math`, `time`), project menu declarations, and limited `spawn`. Backend parity is verified in CI via `examples/backend_conformance.rn` and `examples/backend_language_features.rn`.
- Both Android and the desktop Raylib host (`desktop/raylib_host.c`) render 2D `pixel_rect(...)` canvases alongside 3D `scene3d`/`box3d`/`camera3d` views, with audio playback (`play_sound`/`play_music`/`stop_music`), virtual joysticks, keyboard controls (WASD/Arrows/Space/Enter/R), and `.rh` project import resolution via `ran_load_project_source` in `include/ran.h`.
- `examples/reef_runner.rn` (also registered in `test/main.rn` as `test/reef_runner.rn`) demonstrates a complete playable 2D Ran game with `enum`/`match` state transitions (Menu / Playing / GameOver), animated pixel-art diver and jellyfish sprites, `include/aabb.rh` collision detection, dash physics, and audio.
- `editors/vscode/` ships the VS Code / Cursor / VSCodium language extension (`ehekufa.ran-lang`) with TextMate highlighting for `.rn`/`.rh`, 26 snippets, and the `Ran Deep Sea` color theme.
- `include/ran.h` documents the reverse embedding ABI (`ran_run_source`, `ran_run_source_with_event`, `ran_load_project_source`, `ran_list_games`, `ran_free_string`). A narrow C ABI FFI (`i64`, `*const u8`, up to six args) is available to the interpreter and native/C builds; Android packages the Box2D/Box3D `ran_physics` shared bridge. Broader ABI types, callbacks, and full ownership/lifetime verification remain future work; see [`ffi-design.md`](ffi-design.md).

## Scope of the “10k-line game” goal

A large game should be possible because the language, libraries, assets, and tooling compose well—not because the language requires thousands of lines for basic features. The first real sample should be deliberately small and testable. The architecture must not impose a small source-size limit as a proxy for language capability; limits should be documented resource-safety limits and configurable where appropriate.
