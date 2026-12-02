# Ran / Singularity

[English](README.md) · [Скачать (Releases)](https://github.com/ehekufa/ranlang/releases) · [Подготовка релиза и быстрый старт](docs/release.md)

**Singularity — основной компилятор Ran.** Лексер, проверка типов и генерация C11 написаны на Ran. Для сборки из чистого checkout достаточны Bash и системный C11-компилятор; Cargo, Rust, C++ и VM не нужны.

```sh
./singularity bootstrap
./singularity run examples/hello.rn
./singularity check examples/arena_project
./singularity build examples/ffi_linked.rn --c-source tests/ffi_test_library.c -o ffi-demo
```

На Windows используйте Git Bash и MinGW GCC. Первый запуск собирает проверяемый C11-снимок компилятора и устанавливает переносимый SDK в `build/singularity-sdk`. После установки `check` не требует C-компилятора, а `emit-c` вызывает его только для проектов с Amber. `build` и `run` вызывают `CC`: он компилирует и сгенерированный код, и `.c`, указанные через `--c-source`. C-библиотеки можно подключать без переписывания. [Команды и ограничения](docs/singularity.md) · [Самосборка](docs/bootstrap.md).

## «It’s Time!» — Amber и «Пломба»

Amber создаёт неизменяемый массив при сборке. **Пломба** (`fuse`) проверяет
готовые значения, прежде чем они попадут в целевую программу:

```ran
amber table: frozen [i64] = build(2) fuse increasing;

amber fn build(out: [i64]) {
    out[0] = 21;
    out[1] = 42;
}

amber fn increasing(values: frozen [i64]) -> bool {
    return values[0] < values[1];
}

fn main() {
    print(table[1]); // 42
}
```

Если `increasing` вернёт `false`, сборка остановится и не заменит предыдущий
результат. Код сборщика и проверки не попадает в итоговую программу.
[Документация Amber](docs/amber.md) · `./singularity run examples/amber.rn`

## Дополнения `.rnc`

Подключайте небольшие [библиотеки `.rnc`](docs/rnc.md) через `import`. Они
могут объявлять классы-значения и методы вроде `Vec2::new(3, 4)`. Singularity
превращает их в структуры и функции C11, без C++-рантайма и скрытых аллокаций
для классов.

```sh
./singularity run examples/rnc_project # 25
```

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
