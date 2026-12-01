# Ran / Singularity

[English](README.md)

**Singularity — основной компилятор Ran.** Лексер, проверка типов и генерация C11 написаны на Ran. Для сборки из чистого checkout достаточны Bash и системный C11-компилятор; Cargo, Rust, C++ и VM не нужны.

```sh
./singularity bootstrap
./singularity run examples/hello.rn
./singularity check examples/arena_project
./singularity build examples/ffi_linked.rn --c-source tests/ffi_test_library.c -o ffi-demo
```

На Windows используйте Git Bash и MinGW GCC. Первый запуск собирает проверяемый C11-снимок компилятора и устанавливает переносимый SDK в `build/singularity-sdk`. После установки `check` и `emit-c` работают без C-компилятора. `build` и `run` вызывают `CC`: он компилирует и сгенерированный код, и `.c`, указанные через `--c-source`. C-библиотеки можно подключать без переписывания. [Команды и ограничения](docs/singularity.md) · [Самосборка](docs/bootstrap.md).

## Neon Vault — 3D-игра

Собери три энергокапсулы, обходи патруль и доберись до выхода до того, как закончится кислород. **WASD / стрелки** — движение, **R** — заново, **Esc** — выйти. Игровая логика и генератор музыки — на Ran; Raylib и тонкий адаптер ввода, 3D и звука — на C.

Игра собирается для Linux и Windows x86-64, а также для Android (ARM64 и x86-64) с сенсорным управлением.

На Linux с CMake, заголовками X11 и OpenGL:

```sh
bash tools/package-neon-vault.sh build/singularity-sdk build/neon-vault-release
./build/neon-vault-release/game/neon-vault
```

CI проверяет диапазон **2–8 МБ** для распакованного комплекта «игра + SDK» на ПК и подписанного игрового APK для Android. [Запуск и сборка по платформам](games/neon-vault/README.md).

Android AOT остаётся отдельным консольным APK без VM. [Сборка Android](docs/singularity.md#android-aot-native-console-programs). Графические библиотеки [cgui](cgui/) и физики сохранены; старые игры на API удалённой VM не стали автоматически совместимыми.

## Проверка

```sh
bash tools/bootstrap-check.sh
```

Тест сравнивает снимок и перевод следующих поколений побайтно, проверяет нативные программы, C FFI и обработку ошибок.

[MIT](LICENSE)
