ы́<img width="100" height="100" alt="1000037472" src="https://github.com/user-attachments/assets/b74d1f1d-fbc5-48bf-acaa-ab0110084c1e" /

# C+ (cplang) 1.0.0 — CpH26NY New Year Edition

**C+ (cplang)** — my open-source programming language with a Rust frontend and C++/C11 backend. It supports basic syntax (`fn main()`, `let`, loops, structs), hybrid memory management (`Arc` and manual allocation), basic multithreading, FFI and standard modules (`json`, `fs`, `math`, `time`) 
## Language 
English|[Русский](README.md) 
    
## How to build

```sh
cargo test
cargo run -- check examples/hello.cp
cargo run -- build examples/hello.cp -o hello
./hello
```

It comes with basic 3D rendering via Raylib, Box2D/Box3D physics, a C11 GUI library and Android support (JNI + OpenGL ES 3.0). Still in active development, so recursion, nested structs, `enum`/`match` and `defer` arent implemented yet.
