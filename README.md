# CpH26NY — C+ New Year Edition

CpH26NY — праздничная новогодняя версия open-source прототипа языка C+ (файлы `.cp`, заголовки `.hp`) на MIT. Идея языка описана в [Agent.md](Agent.md), а принципы дизайна и план возможностей — в [docs/language-design.md](docs/language-design.md). Rust-фронтенд разбирает C+, а C++-бэкенд сначала пробует собственный нативный **Singularity backend** (Linux x86-64). Если он не поддерживает программу или сборка не проходит, компилятор сообщает причину и автоматически использует резервный C backend. C runtime предоставляет базовые функции и потоки. Библиотека **cgui** задаёт общую C ABI-модель окон и контейнеров, трёхэтапного frame lifecycle, фона, текста, кнопок, image-кнопок и редакторов с рендерингом через platform callbacks. Android-приложение CpH26NY связывает через JNI общий Rust C+ frontend/runtime и cgui core. Выбранный `.cp` компилируется тем же frontend, что и CLI; на телефоне выполняется общий IR interpreter backend.

## Быстрый старт: компилятор

Для CLI нужны Rust (edition 2021), C++17-компилятор `c++` и C11-компилятор `cc` (например, clang, GCC или MinGW). Runtime использует pthread на Linux/macOS/Android и Win32 threads на Windows.

```sh
cargo test
cargo run -- check examples/hello.cp
cargo run -- emit-c examples/hello.cp -o examples/hello.c
cargo run -- build examples/hello.cp -o hello
./hello
cargo run -- run examples/hello.cp
cargo run -- run             # интерактивно спросит файл; по умолчанию main.cp
cargo run                    # такой же запрос main.cp
```

Поддерживаемый срез интерпретатора C+ включает `fn main()`, глобальные и локальные `let`/`let mut`, функции с параметрами `i64` и `return;` без возвращаемого значения, целые десятичные/hex-литералы, `bool`, строки с конкатенацией через `+`, целочисленные массивы фиксированного размера (`let mut data = [1, 2, 3]`, `data[i]`), checked-арифметику, сравнения, логические операторы, `if`/`else`, `while`, `print(...)`, `game(...)`, ограниченные `spawn` и узкий FFI. В Android/IR UI-runner значения глобальных `let mut` переживают нажатия кнопок этой же программы и сбрасываются при новом запуске. Индексация проверяет границы во время выполнения; массивы пока содержат только `i64`, не расширяются, не печатаются целиком и передаются между функциями только через глобальное состояние. Рекурсивные и возвращающие значение функции, `for`, структуры и универсальные коллекции пока не реализованы. Часть новых возможностей (функции/массивы) пока предназначена для общего IR interpreter; parity с C/Singularity backends ещё нужно покрыть и проверить. `spawn` запускает независимую задачу; внутри него пока разрешён только `print` без захвата внешних переменных, а задачи автоматически дожидаются завершения перед выходом из `main`. Пример:

```cp
fn main() {
    let answer = 40 + 2;
    print("Привет, C+!");
    print(answer);
}
```

Минимальная многозадачность уже есть: `spawn` запускает блок на отдельном системном потоке; C runtime автоматически присоединяет задачи перед выходом из `main`.

```cp
fn main() {
    spawn { print("worker A"); }
    spawn { print("worker B"); }
    print("main continues");
}
```

`cp` без аргументов или `cp run` спрашивает, какой файл запустить; пустой ответ означает `main.cp`. Можно указать файл (`cp run test/ny.cp`) или папку проекта — тогда компилятор ищет в ней `main.cp`. Директива `import "relative/path.hp";` рекурсивно подключает `.cp`/`.hp`-файлы из каталога проекта; повторные подключения игнорируются, циклы и выход за каталог проекта отклоняются. Импортируемые `.hp`-фрагменты могут содержать `unsafe extern` и другие поддерживаемые верхнеуровневые объявления; функции и глобальные переменные поддерживаются IR interpreter, однако backend parity для новых функций/массивов пока не подтверждён. `cp run`, Singularity и C backend используют общий IR и поддерживают `let mut`, присваивание, `bool`, логические операторы, целочисленные сравнения, унарные операторы, `if`/`else` и `while`; C backend также поддерживает `spawn`. В `unsafe extern "C"` доступен пока узкий FFI: до шести аргументов `i64`/`*const u8` и возврат `i64`. Объявление может указывать библиотеку, например `unsafe extern "C" from "./libmath.so" { fn add(a: i64, b: i64) -> i64; }`; runtime (`cp run`) и C fallback (`cp build`) загружают `.so`/`.dylib` или `.dll` по указанному пути. Объявления без `from` продолжают использовать символы, доступные текущему процессу/линкеру; статические и обычные link-флаги по-прежнему задаются через `--link-lib NAME`, `--link-search DIR` и `--link-arg ARG`. Singularity переключает FFI с `from` на C fallback. FFI небезопасен: собирай и запускай только доверенный код. `cp check` выполняет лексический, синтаксический и базовый типовой разбор. `cp emit-c` принудительно использует C backend и сохраняет сгенерированный C; для ручной сборки нужны `runtime/cplus_runtime.c`, include-путь `runtime/`, а на Unix — `-pthread` (и `-ldl` на Linux). `cp build` сначала пробует Singularity (Linux x86-64), а при неподдерживаемой платформе или конструкции переключается на C backend. Для сборки C++-бэкенда используется `CXX` (по умолчанию `c++`), для native/C-компиляции — `CC` (по умолчанию `cc`). Между Rust-фронтендом и бэкендами используется версионированный IR `CPLUS_IR_V1`.

## cgui — GUI-библиотека

`cgui/` — отдельное переносимое C11-ядро GUI: модель дерева виджетов и callback-интерфейс для нативного рендерера. Оно собирается для desktop, Android и iOS; см. [`cgui/README.md`](cgui/README.md). Нативные драйверы для всех ОС ещё развиваются: Android UI теперь рисуется отдельным OpenGL ES 3.0 renderer на C/JNI; Java Activity оставлена как лёгкий GLSurfaceView host и мост для Android lifecycle/touch, а не как система Android Views. iOS workflow пока собирает XCFramework самого cgui core.

## CpH26NY Android APK

Android Studio-проект находится в корне. При запуске приложение загружает `test/snake.cp`: там находится самостоятельная пошаговая реализация на C+ — состояние тела, направление, еда, рост, столкновения, очки, построение поля и обработка кнопок написаны прямо в исходнике, без вызова `snake()` и без готовой библиотеки игры. C+ runner сохраняет изменяемые глобальные значения между нажатиями кнопок текущей игры. `test/main.cp` содержит каталог запуска и больше пяти строк исполняемого кода. Нативный OpenGL ES renderer остаётся в проекте для общего UI; в нём также сохранена отдельная анимированная нативная Snake-реализация с квадратной сеткой, свайпами/D-pad, интерполяцией движения, появлением еды, реакцией головы и fade/slide game-over. Её compile-time параметры `SNAKE_GRID_SIZE` и `SNAKE_BUTTON_ROUNDNESS_PERCENT` находятся в `app/src/main/cpp/cgui_gl.c` (8–24 клеток, 0–100%). Java Activity служит Android-host адаптером для lifecycle и системной темы. Тема Android определяется через `Configuration.uiMode` в Java и передаётся нативному C-рендереру по JNI. `Icon.png` используется как иконка приложения; интерфейсные логотипы и надписи с брендингом убраны. Android renderer включает встроенный массив Roboto (OFL) через stb_truetype, dp-геометрию с учётом плотности экрана и SDF-иконки. Vulkan и переключение графического backend пока отсутствуют.

В APK упаковываются `.cp`/`.hp`, изображения и аудио из `test/`, а также ресурсы из `assets/` и `.hp` из `include/`. `import "relative/path.hp";` подключает модуль проекта; циклические импорты и выход за каталог блокируются, лимиты — 64 файла и 16 МиБ суммарно. Встроенная новогодняя библиотека `include/new_year.hp` предоставляет последовательный API: `tree_set_pos`, `tree_set_size`, `tree_set_tiers`, `tree_set_style`, `tree_set_lights`, затем `tree_draw`; для снега — `snow_config` и `snow_draw`. Эти вызовы сериализуются runtime и рисуются нативным GLES-рендерером. Полный пример: `test/new_year_demo.cp` (демо пока не добавлено как экран/пункт запуска, поскольку приложение намеренно стартует сразу в змейке). Для Android-ресурсов также доступны `image(...)`, `play_sound(...)`, `play_music(...)` и `stop_music()`; изображения декодируются Android API и загружаются как GL-текстуры, аудио воспроизводит host через MediaPlayer. Подробный план реализации — [`docs/roadmap.md`](docs/roadmap.md).

Workflow [builds.yml](.github/workflows/builds.yml) запускает сборки при push, pull request и вручную (`workflow_dispatch`). Android всегда выдаёт debug APK, а persistently signed release APK — когда настроены Actions secrets, описанные в [`docs/android-signing.md`](docs/android-signing.md):

- Linux, Windows и macOS: компилятор C+ + библиотека cgui; выполняются тесты и smoke-тест Singularity/C fallback.
- Android: CpH26NY APK с cgui JNI для arm64 и x86-64.
- iOS: `cgui.xcframework` для устройства arm64 и симулятора arm64. Это framework библиотеки, пока не готовое iOS-приложение.

Сборки доступны в Actions → запуск workflow → Artifacts (`cph26ny-linux-*`, `cph26ny-windows-*`, `cph26ny-macos-*`, `cph26ny-android-apk`, `cph26ny-ios-cgui-xcframework`).

Для локальной сборки APK нужны JDK 17, Android SDK/NDK 27.2, Gradle 8.9 и Rust stable с Android targets (Gradle собирает общий Rust runtime для arm64 и x86-64):

```sh
rustup target add aarch64-linux-android x86_64-linux-android
gradle --no-daemon :app:assembleDebug
```

APK появится в `app/build/outputs/apk/debug/app-debug.apk`.

## Структура

- `src/main.rs` — CLI и desktop build/run.
- `src/frontend.rs` — parser, type checks и генерация общего IR; `src/lexer.rs` — лексер, `src/runtime.rs` — IR interpreter.
- `src/lib.rs` — тот же frontend/interpreter для JNI/Android; не отдельный Java parser.
- `backend/main.cpp` — C++17 Singularity backend (IR → Linux x86-64 assembly) и резервный C emitter.
- `runtime/` — небольшой C runtime для вывода значений.
- `main.cp` — файл по умолчанию для интерактивного запуска из корня проекта.
- `examples/` — примеры `.cp`.
- `app/` — Android Playground: тонкий Java GLSurfaceView host, нативный OpenGL ES UI/JNI renderer и C+ JNI runtime bridge.
- `cgui/` — переносимое GUI-ядро, CMake-сборка и тесты.
- `.github/workflows/builds.yml` — сборки Linux/Windows/macOS/Android/iOS.
- `Agent.md` — исходный замысел C+.
- `docs/language-design.md` — простые принципы языка, планируемая многопоточность и статус возможностей.

## Ограничения и следующие шаги

Это ранний прототип, не полноценная замена C/C++/Rust. Singularity генерирует Linux x86-64 assembly; `spawn` и неподдерживаемые платформы автоматически идут через C backend. Есть ограниченный `unsafe extern "C"` для C ABI символов: линкер-доступные объявления и динамическая загрузка указанной через `from` библиотеки (`.so`/`.dylib`/`.dll`) в interpreter и C fallback. Это не добавляет указатели как значения C+, callbacks или сложные ABI-типы; они пока не реализованы. Также пока нет пользовательских функций помимо `main`, `defer`, массивов/срезов, `Option`/`Result`, структур, enum/match, передачи данных/результатов между задачами и Python/ML-моста. C runtime включает базовый вывод и потоки через pthread/Win32. cgui — переносимое core и API для renderer callbacks, а не готовый набор native drivers; iOS workflow собирает библиотеку, но не приложение. План — развивать язык постепенно и покрывать каждую возможность тестами. Android-приложение запускает поддерживаемый срез C+ через общий Rust frontend и IR interpreter; оно упаковывает несколько исходных файлов и обрабатывает ограниченные `import`-фрагменты, но не предоставляет полный native toolchain на устройстве.
