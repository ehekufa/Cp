# Ran

[English](README.md)

Ran — компилируемый язык с файлами `.rn`, заголовками `.rh`, явным управлением ресурсами и C ABI. **В этой версии нет VM и интерпретатора.**

## Нативный запуск

Для переходного `rn` нужны Rust/Cargo и системные компиляторы C/C++:

```sh
cargo run -- run examples/hello.rn
cargo run -- run --check-leaks examples/manual_memory.rn
cargo run -- new my-app
cargo run -- run my-app
```

`rn run` компилирует временный нативный бинарник через C11 и запускает его в текущем каталоге. Аргументы программы передаются после `--`. Команда `check` проверяет исходники, `emit-c` сохраняет C11, `build` сохраняет бинарник. Режимы `build --backend native` и `emit-asm` используют ограниченный генератор для Linux x86-64. У `build --backend auto` запасной путь — C11, а не интерпретатор.

## Автономный компилятор на Ran

```sh
cargo run -- build compiler/bootstrap.rn --backend c -o ./ran-seed
bash tools/singularity-install.sh ./ran-seed ./ran-sdk
./ran-sdk/bin/singularity run --check-leaks examples/arena_project
```

На Windows нужны Git Bash и MinGW GCC; у начального бинарника должен быть суффикс `.exe`. После установки SDK не нужны Rust, Cargo, C++ и исходный репозиторий. Для `build` и `run` нужен системный C-компилятор; `check` и `emit-c` обходятся без него. [Сборка SDK](docs/singularity.md) · [Поддерживаемое ядро Ran](docs/bootstrap.md).

## Android

Android AOT собирает нативную консольную программу для ARM64 и x86-64 и упаковывает её в APK без исходников Ran и без VM:

```sh
bash tools/singularity-android-apk.sh ./ran-sdk/bin/singularity examples/android_aot.rn ./singularity-aot.apk
```

[Требования и инструкция](docs/singularity.md#android-aot-native-console-programs).

Вместе с VM сняты старый Android-плейграунд, хост скриптов Raylib, C API запуска строк с исходником, флаги `--ran-parser` / `--ran-lexer` и старые JSON/строковые файловые функции. Исходники игр сохранены как примеры, но пока не запускаются. Отдельные библиотеки [cgui](cgui/) и [физики](docs/raylib-3d.md) сохранены.

## Проверки

```sh
cargo test
bash tools/bootstrap-check.sh
```

Bootstrap сравнивает C11 трёх поколений и запускает нативные тесты с ожидаемым выводом и проверкой утечек. [Что осталось перенести](docs/roadmap.md) · [Лицензия MIT](LICENSE).
