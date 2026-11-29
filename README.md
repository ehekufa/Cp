![1000037472](https://github.com/user-attachments/assets/0d1b7da9-ba92-4245-9bac-15d3837f0537)
# C+ (cplang) 1.0.0 — CpH26NY New Year Edition

**C+ (cplang)** — мой опенсорс язык с компилятором на Rust и бэкендом на C++/C11. Поддерживает базовый синтаксис (`fn main()`, `let`, циклы, структуры), работу с памятью (`Arc`, ручное выделение), базовую многопоточность, FFI и стандартные модули (`json`, `fs`, `math`, `time`).

## Язык 
Русский | [English](README.en.md)

## Как собрать

```sh
cargo test
cargo run -- check examples/hello.cp
cargo run -- build examples/hello.cp -o hello
./hello
```

В комплекте есть базовый 3D-рендер через Raylib, физика Box2D/Box3D, GUI-библиотека на C11 и поддержка Android (JNI + OpenGL ES 3.0). Проект в активной разработке, поэтому пока нет рекурсии, вложенных структур, `enum`/`match` и `defer`.

## где скачать? 
Скачать готовые сборки и APK можно в разделе [Releases](https://github.com/ehekufa/Cplang/releases)
