# C+ 1.0.0 — CpH26NY New Year Edition

C+ 1.0.0 — первая версия компилятора/IR runtime; Android-приложение и его `versionName` этим релизом не меняются. CpH26NY — праздничная новогодняя версия open-source проекта языка C+ (файлы `.cp`, заголовки `.hp`) на MIT. Идея языка описана в [Agent.md](Agent.md), а принципы дизайна и план возможностей — в [docs/language-design.md](docs/language-design.md). Rust-фронтенд разбирает C+, а C++-бэкенд сначала пробует собственный нативный **Singularity backend** (Linux x86-64). Если он не поддерживает программу или сборка не проходит, компилятор сообщает причину и автоматически использует резервный C backend. C runtime предоставляет базовые функции и потоки. Библиотека **cgui** задаёт общую C ABI-модель окон и контейнеров, трёхэтапного frame lifecycle, фона, текста, кнопок, image-кнопок и редакторов с рендерингом через platform callbacks. Android-приложение CpH26NY связывает через JNI общий Rust C+ frontend/runtime и cgui core. Выбранный `.cp` компилируется тем же frontend, что и CLI; на телефоне выполняется общий IR interpreter backend.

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

Поддерживаемый срез интерпретатора C+ включает `fn main()`, глобальные и локальные `let`/`let mut`, типизированные функции с параметрами `i64`, `bool`, `str` и `[i64]`, а также возврат `i64`, `bool` и `str` через `return value;`. Простые `struct` без наследования поддерживают поля типов `i64`, `bool`, `str` и `[i64]`; доступ и изменение полей записываются как `player.health`. Массивы `[i64]`, передаваемые в функции, разделяют хранилище: изменение элемента внутри функции видно вызывающему коду. Heap-массивы создаются через `alloc_array(length)`, их длина читается через `array_len(array)`, а `free(array)` освобождает память; runtime обнаруживает двойное освобождение и обращение к уже освобождённому массиву. Для массивов действует гибридная схема: литералы и обычные копии используют автоматические `Arc`-ссылки с детерминированным освобождением последней ссылки, а `alloc_array/free` даёт явное управление данными; ограничения и точная семантика описаны в [`docs/memory-model.md`](docs/memory-model.md). Массивы пока содержат только `i64`, имеют фиксированную длину и не печатаются целиком. `for (let mut i = start; condition; i = update)` поддерживает счётчик типа `i64`; `break` и `continue` корректно закрывают блоковые runtime-области и доступны во вложенных циклах. Рекурсия, произвольные `for`-инициализаторы/обновления, вложенные структуры, `defer` и универсальные коллекции пока не реализованы. Остальной поднабор включает целые десятичные/hex-литералы, строки с конкатенацией через `+`, индексирование с runtime-проверкой границ, checked-арифметику, сравнения, логические операторы, `if`/`else`, `while`, `print(...)`, `game(...)`, renderer-команды `pixel(x, y, 0xRRGGBB)`, `pixel_rect(...)`, `scene3d(width, height, depth)`, `box3d(x, y, z, width, height, depth, 0xRRGGBB)`, `camera3d(x, y, z, yaw)`, `Joystick(x, y, size, "purpose")`, `joystick_x("purpose")`, `joystick_y("purpose")`, `joystick_active("purpose")` и скрытый host-event `tick()`, ограниченные `spawn` и узкий FFI. В Android/IR UI-runner значения глобальных `let mut` переживают нажатия кнопок этой же программы и сбрасываются при новом запуске. Часть функций/массивов пока предназначена для общего IR interpreter; parity с C/Singularity backends ещё нужно покрыть и проверить. `spawn` запускает независимую задачу; внутри него пока разрешён только `print` без захвата внешних переменных, а задачи автоматически дожидаются завершения перед выходом из `main`. Пример:

```cp
fn main() {
    let answer = 40 + 2;
    print("Привет, C+!");
    print(answer);
}
```

Пример передачи массива без глобального состояния находится в [`examples/array_arguments.cp`](examples/array_arguments.cp), пример `struct` и ручной памяти — в [`examples/manual_memory.cp`](examples/manual_memory.cp), AABB-пересечения и упор в стены — в [`examples/aabb_2d.cp`](examples/aabb_2d.cp) и [`examples/aabb_3d.cp`](examples/aabb_3d.cp). Стандартные C+ AABB/physics-модули импортируются как `import "box2d";`, `import "box3d";` или `import "aabb";`; для импорта также доступна короткая форма `imp`, например `imp "include/new_year.hp";`. Исходники настоящих C-движков Box2D/Box3D включены в `third_party` и добавлены в native CMake-сборки. Импорты `box2d` и `box3d` предоставляют поколения-защищённые handle-функции для миров, тел, box/circle/sphere-форм, gravity, fixed-step simulation, скорости, силы и чтения позиций/скоростей; прежние лёгкие AABB-функции сохранены. Нативный мост использует C ABI `cplus_physics`; координаты/размеры/скорости/силы/gravity, а также плотность и трение передаются как целые тысячные доли, шаг — в микросекундах, типы тел `STATIC/KINEMATIC/DYNAMIC` — `0/1/2`, а ошибки операций возвращают `-1` (getter-ошибка — `INT64_MIN`). Примеры — `examples/box2d_physics.cp` и `examples/box3d_physics.cp`. Запуск: `cargo run -- run <путь-к-файлу>`. Пример программного пиксель-арта — [`examples/pixel_art.cp`](examples/pixel_art.cp). Параметр `[i64]` — общее ссылочное значение на runtime-хранилище, не сырое указательное значение C+.

Минимальная многозадачность уже есть: `spawn` запускает блок на отдельном системном потоке; C runtime автоматически присоединяет задачи перед выходом из `main`.

```cp
fn main() {
    spawn { print("worker A"); }
    spawn { print("worker B"); }
    print("main continues");
}
```

`cp` без аргументов или `cp run` спрашивает, какой файл запустить; пустой ответ означает `main.cp`. Можно указать файл (`cp run test/ny.cp`) или папку проекта — тогда компилятор ищет в ней `main.cp`. Директива `import "relative/path.hp";` рекурсивно подключает `.cp`/`.hp`-файлы из каталога проекта; повторные подключения игнорируются, циклы и выход за каталог проекта отклоняются. Импортируемые `.hp`-фрагменты могут содержать `unsafe extern` и другие поддерживаемые верхнеуровневые объявления; функции и глобальные переменные поддерживаются IR interpreter, однако backend parity для новых функций/массивов пока не подтверждён. `cp run`, Singularity и C backend используют общий IR и поддерживают `let mut`, присваивание, `bool`, логические операторы, целочисленные сравнения, унарные операторы, `if`/`else` и `while`; C backend также поддерживает `spawn`. В `unsafe extern "C"` доступен пока узкий FFI: до шести аргументов `i64`/`*const u8` и возврат `i64`. Объявление может указывать библиотеку, например `unsafe extern "C" from "./libmath.so" { fn add(a: i64, b: i64) -> i64; }`; runtime (`cp run`) и C fallback (`cp build`) загружают `.so`/`.dylib` или `.dll` по указанному пути. Объявления без `from` продолжают использовать символы, доступные текущему процессу/линкеру; статические и обычные link-флаги по-прежнему задаются через `--link-lib NAME`, `--link-search DIR` и `--link-arg ARG`. Singularity переключает FFI с `from` на C fallback. FFI небезопасен: собирай и запускай только доверенный код. `cp check` выполняет лексический, синтаксический и базовый типовой разбор. `cp emit-c` принудительно использует C backend и сохраняет сгенерированный C; для ручной сборки нужны `runtime/cplus_runtime.c`, include-путь `runtime/`, а на Unix — `-pthread` (и `-ldl` на Linux). `cp build` сначала пробует Singularity (Linux x86-64), а при неподдерживаемой платформе или конструкции переключается на C backend. Для сборки C++-бэкенда используется `CXX` (по умолчанию `c++`), для native/C-компиляции — `CC` (по умолчанию `cc`). Между Rust-фронтендом и бэкендами используется версионированный IR `CPLUS_IR_V1`.

## Стандартные модули JSON и файловой системы

`import "json";` предоставляет проверяемые JSON-поля (`json_get_raw`, `json_get_string`, `json_get_i64`, `json_get_bool`, `json_has`) и экранирование/сборку scalar-значений. `import "fs";` предоставляет `read_file`, `write_file` и `file_exists` с лимитом файла 16 МиБ. Подробная семантика и пример — [`docs/stdlib-json-fs.md`](docs/stdlib-json-fs.md), полный пример — [`examples/json_fs.cp`](examples/json_fs.cp). На этом этапе API работает в IR-интерпретаторе; parity для C/Singularity backend ещё не заявлен.

## Плавающая точка, math и time

Добавлен scalar `f64` (литералы, арифметика, сравнения, функции и поля `struct`) и модули `import "math";` / `import "time";` для `sin`, `cos`, `sqrt`, `atan2`, `rand` и monotonic timer API. Эта реализация пока работает в IR-интерпретаторе; native C/Singularity parity ещё не готов. Точный список и ограничения — [`docs/stdlib-math-time.md`](docs/stdlib-math-time.md), запускаемый пример — [`examples/float_math.cp`](examples/float_math.cp).

## Raylib и 3D

`scene3d`/`box3d` задают лёгкий C+ API общей 3D-сцены; `camera3d(x, y, z, yaw)` задаёт позицию и направление FPS-камеры в Raylib и Android GLES host; `tick()` позволяет отделить пошаговую игровую логику от цикла host. `Joystick(x, y, size, "purpose")` создаёт аналоговый сенсорный/мышиный стик с нормализованным центром X/Y в диапазоне 0..1000 и диаметром Size в dp; строковый purpose — уникальное назначение/id, которое читается через `joystick_x`, `joystick_y` (ось от -100 до 100) и `joystick_active`. Для desktop добавлен Raylib 5.5 host: Raylib рендерит 3D-сцену и управляет одним окном/OpenGL-контекстом, а после `EndMode3D` поверх сцены рисуется 2D overlay через общий cgui widget core и desktop-renderer на Raylib. Кнопки и статусы идут через cgui; джойстики пока остаются специализированными игровыми контролами. Android использует отдельный GLES renderer в `app/src/main/cpp/cgui_gl.c`; его FPS-режим проецирует видимые грани 3D-боксов перспективно, а Raylib desktop host сохраняет собственную реализацию камеры. Raylib исходники лежат в `third_party/raylib` и включают upstream LICENSE. На Android команда сцены идёт в GLES3 renderer, а стики и кнопки обрабатывает host. Пример простой FPS-арены — `examples/capsule_shooter.cp`; Android запускает синхронную копию `test/capsule_shooter.cp` и использует GLES-перспективную камеру.

Пример полноценной трёхмерной змейки с перемещением по X/Y/Z, едой, столкновениями и шестью направлениями: [`examples/snake_3d.cp`](examples/snake_3d.cp). Полный API и команды сборки Raylib-host описаны в [`docs/raylib-3d.md`](docs/raylib-3d.md). Для Linux/macOS: сначала `cargo build --release --lib`, затем CMake из `desktop/` с `CPLUS_LIBRARY` на собранный cdylib; на Linux необходимы стандартные X11/OpenGL dev-пакеты.

## cgui — GUI-библиотека

`cgui/` — отдельное переносимое C11-ядро GUI: модель дерева виджетов и callback-интерфейс для нативного рендерера. Оно собирается для desktop, Android и iOS; см. [`cgui/README.md`](cgui/README.md). Нативные драйверы для всех ОС ещё развиваются: Android UI теперь рисуется отдельным OpenGL ES 3.0 renderer на C/JNI; Java Activity оставлена как лёгкий GLSurfaceView host и мост для Android lifecycle/touch, а не как система Android Views. iOS workflow пока собирает XCFramework самого cgui core.

## CpH26NY Android APK

Android Studio-проект находится в корне. При запуске приложение загружает `test/capsule_shooter.cp`: компактную FPS-арену с закрытыми стенами, джойстиками перемещения и поворота камеры, прыжком, выстрелом и преследующим врагом. Пример `examples/capsule_shooter.cp`, `main.cp` и запускаемый Android-источник `test/capsule_shooter.cp` теперь показывают одну FPS-арену; Android отрисовывает её через GLES. Старая `test/snake_3d.cp` и исходный `test/snake.cp` остаются дополнительными примерами. Нативная OpenGL ES renderer сохраняет отдельный анимированный Snake demo режим. C+ runner сохраняет изменяемые глобальные значения между нажатиями кнопок текущей игры. `test/main.cp` содержит каталог запуска и больше пяти строк исполняемого кода. Нативный OpenGL ES renderer остаётся в проекте для общего UI; в нём также сохранена отдельная анимированная нативная Snake-реализация с квадратной сеткой, свайпами/D-pad, интерполяцией движения, появлением еды, реакцией головы и fade/slide game-over. Её compile-time параметры `SNAKE_GRID_SIZE` и `SNAKE_BUTTON_ROUNDNESS_PERCENT` находятся в `app/src/main/cpp/cgui_gl.c` (8–24 клеток, 0–100%). Java Activity служит Android-host адаптером для lifecycle и системной темы. Тема Android определяется через `Configuration.uiMode` в Java и передаётся нативному C-рендереру по JNI. `Icon.png` используется как иконка приложения; интерфейсные логотипы и надписи с брендингом убраны. Android renderer включает встроенный массив Roboto (OFL) через stb_truetype, dp-геометрию с учётом плотности экрана и SDF-иконки. Vulkan и переключение графического backend пока отсутствуют.

В APK упаковываются `.cp`/`.hp`, изображения и аудио из `test/`, а также ресурсы из `assets/` и `.hp` из `include/`. `import "relative/path.hp";` подключает модуль проекта; циклические импорты и выход за каталог блокируются, лимиты — 64 файла и 16 МиБ суммарно. Встроенная новогодняя библиотека `include/new_year.hp` предоставляет последовательный API: `tree_set_pos`, `tree_set_size`, `tree_set_tiers`, `tree_set_style`, `tree_set_lights`, затем `tree_draw`; для снега — `snow_config` и `snow_draw`. Эти вызовы сериализуются runtime и рисуются нативным GLES-рендерером. Полный пример: `test/new_year_demo.cp` (демо пока не добавлено как экран/пункт запуска, поскольку приложение запускает Capsule Clash по умолчанию). Для Android-ресурсов доступны `image(...)`, `pixel_rect(x, y, width, height, 0xRRGGBB)`, `play_sound(...)`, `play_music(...)` и `stop_music()`. Pixel Art открывается кнопкой в приложении: встроенный offline HTML-редактор позволяет рисовать кистью или импортировать картинку до 10 МиБ, сохранить пропорции при уменьшении до сетки 1–128×1–128, свести её к палитре до 32 цветов, проверить программу C+ встроенным runtime, скопировать код или сохранить `.cp`. Генератор объединяет совпадающие соседние пиксели в цветные прямоугольники; редактор не вкладывает исходное фото в код. Android runtime переводит `pixel_rect`-команды в текстуру OpenGL ES с nearest-neighbor фильтром; лимит — 8192 прямоугольника и 4 млн пикселей для результирующего холста. Фото не всегда сожмётся в код меньше, чем WebP/PNG, зато для flat pixel art палитра и объединение областей дают компактный исходник. Самостоятельный редактор находится в [`tools/pixel_studio.html`](tools/pixel_studio.html). `image(...)` по-прежнему загружает проектные картинки, аудио воспроизводит host через MediaPlayer. Подробный план реализации — [`docs/roadmap.md`](docs/roadmap.md).

Workflow [builds.yml](.github/workflows/builds.yml) запускает сборки при push, pull request и вручную (`workflow_dispatch`). Android всегда выдаёт debug APK, а persistently signed release APK — когда настроены Actions secrets, описанные в [`docs/android-signing.md`](docs/android-signing.md):

- Linux, Windows и macOS: компилятор C+ + библиотека cgui; выполняются тесты и smoke-тест Singularity/C fallback.
- Linux: отдельная сборка C+ cdylib и Raylib 3D desktop host.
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
- `third_party/box2d` и `third_party/box3d` — upstream C engines Box2D v3.2.0 и Box3D v0.1.0, подключённые в desktop/Android CMake; версии и лицензии записаны в `UPSTREAM.md`.
- `.github/workflows/builds.yml` — сборки Linux/Windows/macOS/Android/iOS.
- `Agent.md` — исходный замысел C+.
- `docs/language-design.md` — простые принципы языка, планируемая многопоточность и статус возможностей.

## Ограничения и следующие шаги

Это ранний прототип, не полноценная замена C/C++/Rust. Singularity генерирует Linux x86-64 assembly; `spawn` и неподдерживаемые платформы автоматически идут через C backend. Есть ограниченный `unsafe extern "C"` для C ABI символов: линкер-доступные объявления и динамическая загрузка указанной через `from` библиотеки (`.so`/`.dylib`/`.dll`) в interpreter и C fallback. Это не добавляет указатели как значения C+, callbacks или сложные ABI-типы; они пока не реализованы. Функции с параметрами и возвратами, простые `struct` и heap-массивы реализованы в общем IR interpreter; parity с C/Singularity backend ещё не подтверждён. Ещё нет рекурсии, `defer`, вложенных структур, `Option`/`Result`, enum/match, передачи данных/результатов между задачами и Python/ML-моста. C runtime включает базовый вывод и потоки через pthread/Win32. cgui — переносимое core и API для renderer callbacks, а не готовый набор native drivers; iOS workflow собирает библиотеку, но не приложение. План — развивать язык постепенно и покрывать каждую возможность тестами. Android-приложение запускает поддерживаемый срез C+ через общий Rust frontend и IR interpreter; оно упаковывает несколько исходных файлов и обрабатывает ограниченные `import`-фрагменты, но не предоставляет полный native toolchain на устройстве.
