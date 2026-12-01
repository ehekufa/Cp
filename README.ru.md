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

## Cloudline — два платформера в одной игре

В корневом [`main.rn`](main.rn) — **Skybound**, 3D-платформер по парящим садам, и **Lantern Run**, 2D-платформер по сумеречному хребту. Переключение через **Worlds** или **1 / 2**. На Android — аналоговый джойстик и отдельная кнопка прыжка. Уровни, движение, столкновения и контрольные точки меняются в `main.rn`; графика и ввод — в C/Raylib.

```sh
bash tools/package-cloudline.sh build/singularity-sdk build/cloudline-release
./build/cloudline-release/game/cloudline
```

[Запуск на Windows и Android, управление и редактирование уровней](games/cloudline/README.md). Лимит **2–8 МБ** проверяется для распакованного настольного комплекта и для игрового APK.

Android AOT остаётся отдельным консольным APK без VM. [Сборка Android](docs/singularity.md#android-aot-native-console-programs). Графические библиотеки [cgui](cgui/) и физики сохранены; старые игры на API удалённой VM не стали автоматически совместимыми.

## Проверка

```sh
bash tools/bootstrap-check.sh
```

Тест сравнивает снимок и перевод следующих поколений побайтно, проверяет нативные программы, C FFI и обработку ошибок.

[MIT](LICENSE)
