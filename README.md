![1000037472](https://github.com/user-attachments/assets/0d1b7da9-ba92-4245-9bac-15d3837f0537)

# Ran (ranlang) 1.0.0 — RnH26NY New Year Edition

**Ran (ranlang)** — my open-source programming language with `.rn` source files, `.rh` headers, the `rn` CLI, a Rust frontend, and a C++/C11 backend. It supports basic syntax (`fn main()`, `let`, loops, structs), hybrid memory management (`Arc` and manual allocation), basic multithreading, FFI and standard modules (`json`, `fs`, `math`, `time`).

> **Why Ran?** The language is named after **Rán**, the Norse goddess of water and the sea.

## Language
English | [Русский](README.ru.md)

## How to build

```sh
cargo test
cargo run -- check examples/hello.rn
cargo run -- build examples/hello.rn -o hello
./hello
```

It comes with basic 3D rendering via Raylib, Box2D/Box3D physics, a C11 GUI library and Android support (JNI + OpenGL ES 3.0). Still in active development, so recursion, nested structs, `enum`/`match` and `defer` aren't implemented yet.

## Where can I download?
You can download the completed builds and APKs in the [Releases](https://github.com/ehekufa/ranlang/releases).

## 🤖 Development Note
This project was built using an AI-assisted workflow. I designed the language architecture, runtime integration (Raylib, Box2D/Box3D, Android OpenGL ES), and overall direction, using LLMs as a coding partner to accelerate implementation and prototyping. Feedback, bug reports, and PRs are very welcome!
