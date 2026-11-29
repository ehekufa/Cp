# Ran implementation roadmap

This is an implementation plan, not a claim that the features below already exist. The goal is a practical general-purpose language with a C/Rust-like syntax, a Java Android host, and a portable game API. Features will be added in vertical slices: syntax, type checking, runtime, CLI/Android integration, examples, and tests must land together.

## Product principles

- Do not grow the project by adding placeholder LOC. A feature counts as implemented only when it is documented, checked, runnable, and covered by tests.
- Put game rules and application behavior in `.rn` source. Java is a platform host and renderer/input adapter, not a place to hide individual games.
- Keep one language frontend and one documented core runtime for CLI and Android. Platform APIs are adapters behind a stable C ABI.
- Keep the language approachable: familiar braces, explicit types when useful, type inference for locals, actionable diagnostics, and a small standard library.
- Make unsafe/native interop explicit. Do not claim Rust's memory guarantees until ownership and lifetime checks actually enforce them.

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

- Rust code is split into CLI (`src/main.rs`), lexer (`src/lexer.rs`), frontend/parser and IR (`src/frontend.rs`), and interpreter (`src/runtime.rs`). Source spans, a separate type checker, golden diagnostics, and broader language semantics remain future work; backend parity slices are tracked in `examples/backend_conformance.rn` and `examples/backend_language_features.rn`.
- The compiler and C11 backend now support `fn main`, direct and mutual recursion, `let`/`let mut`, `i64`/`f64`, booleans/logical operators, strings, `print`, `return`, `if`/`else if`/`else`, `while`, `for`/`break`/`continue`, nested `struct`s, unit and payload `enum`/`match` (statements and expressions), LIFO block-scoped `defer`, standard modules (`json`, `fs`, `math`, `time`), project menu declarations, and limited `spawn`. Android also has a small pixel-art slice: the offline Pixel Studio editor generates Ran `pixel_rect(...)` commands and the host renders them with nearest-neighbor filtering. This is not yet a general graphics API or a replacement for optimized photo assets.
- `game(title, path)` discovery and an Android project menu exist as an initial integration slice.
- `include/ran.h` documents the reverse embedding ABI (C host calling the Ran runner/menu API). A narrow C ABI FFI (`i64`, `*const u8`, up to six args) is available to the interpreter and native/C builds; Android packages the Box2D/Box3D `ran_physics` shared bridge. Runtime plugin discovery beyond the bundled bridge, richer ABI types, callbacks, and comprehensive cross-platform acceptance tests remain future work; CLI link flags are documented in [`ffi-design.md`](ffi-design.md).
- `test/snake.rn` is currently a printed scene, **not a playable Snake game**. It must not be presented as one until milestone 3/4 is complete.
- The build/test toolchain was unavailable in the last local session (`cargo` was not installed), so the pending menu changes still need CI validation.

## Scope of the “10k-line game” goal

A large game should be possible because the language, libraries, assets, and tooling compose well—not because the language requires thousands of lines for basic features. The first real sample should be deliberately small and testable. The architecture must not impose a small source-size limit as a proxy for language capability; limits should be documented resource-safety limits and configurable where appropriate.
