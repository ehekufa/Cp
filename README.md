# CpH26NY — C+ New Year Edition

CpH26NY — праздничная новогодняя версия open-source прототипа языка C+ (файлы `.cp`, заголовки `.hp`) на MIT. Идея языка описана в [Agent.md](Agent.md), а принципы дизайна и план возможностей — в [docs/language-design.md](docs/language-design.md). Rust-фронтенд разбирает C+, а C++-бэкенд сначала пробует собственный нативный **Singularity backend** (Linux x86-64). Если он не поддерживает программу или сборка не проходит, компилятор сообщает причину и автоматически использует резервный C backend. C runtime предоставляет базовые функции и потоки. Библиотека **cgui** задаёт общую C-интерфейсную модель окон, контейнеров, кнопок и редакторов с рендерингом через platform drivers. Android-приложение CpH26NY связывает через JNI общий Rust C+ frontend/runtime и cgui core. Выбранный `.cp` компилируется тем же frontend, что и CLI; на телефоне выполняется общий IR interpreter backend.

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

Поддерживаемый сейчас срез языка: `fn main()`, `let` с выводом типа (`i64` или строка), целые числа, строковые литералы, переменные, арифметика `+ - * /`, `print(...)`, `return;`, комментарии `//` и базовые блоки `spawn { ... }`. Арифметика учитывает приоритет операций. `spawn` запускает независимую задачу; все задачи автоматически дожидаются завершения перед выходом из `main`. Runtime использует pthread на Linux/macOS/Android и Win32 threads на Windows. Пока внутри блока разрешены только `print` без захвата внешних переменных — это ограничение сделано намеренно, чтобы не допускать гонок данных на раннем этапе. Пример:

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

`cp` без аргументов или `cp run` спрашивает, какой файл запустить; пустой ответ означает `main.cp`. Можно указать файл (`cp run test/ny.cp`) или папку проекта — тогда компилятор ищет в ней `main.cp`. Это текущая точка входа: один выбранный файл, содержащий `fn main()`; импорты других `.cp`/`.hp` файлов ещё не реализованы. `cp run` выполняет программу в общем IR interpreter runtime; он поддерживает `let mut`, присваивание, тип `bool`, логические операторы, целочисленные сравнения, унарный минус, `if`/`else`, `while` и ограниченный `unsafe extern "C"` для вызова уже загруженных 64-битных системных символов с аргументами `i64`/`*const u8`. FFI — небезопасная возможность: запускай только доверенный код. Загрузка пользовательских библиотек и native FFI пока не реализованы. `cp build` и `cp emit-c` пока используют native/C backends и отклоняют эти новые конструкции с поясняющей ошибкой. `cp check` выполняет лексический, синтаксический и базовый типовой разбор. `cp emit-c` принудительно использует резервный C backend и сохраняет C-код (для самостоятельной сборки нужны `runtime/cplus_runtime.c`, `-pthread` и include-путь `runtime/`). `cp build` сначала пробует Singularity, а при неподдерживаемой архитектуре/инструкции или сбое компиляции печатает предупреждение и автоматически переключается на C backend. Для сборки бэкенда используется `CXX` (по умолчанию `c++`), для native/C-компиляции — `CC` (по умолчанию `cc`). Между Rust-фронтендом и бэкендами используется версионированный IR `CPLUS_IR_V1`.

## cgui — GUI-библиотека

`cgui/` — отдельное переносимое C11-ядро GUI: модель дерева виджетов и callback-интерфейс для нативного рендерера. Оно собирается для desktop, Android и iOS; см. [`cgui/README.md`](cgui/README.md). Нативные драйверы для всех ОС ещё развиваются: сейчас Android UI остаётся Java, а iOS workflow собирает XCFramework самого cgui core.

## CpH26NY Android APK

Android Studio-проект находится в корне. Приложение читает корневой `main.cp`, показывает объявленные там `game("Название", "test/program.cp")` пункты и запускает выбранный `.cp` через общий Rust frontend и interpreter runtime; Java отвечает за оболочку Android, не за логику игр. Проектные `.cp` файлы упаковываются в Android assets, выполнение идёт в фоновом потоке. Лимит одного исходника — 16 МиБ. Это стартовый механизм меню, а не полноценный игровой runtime: импортов, игрового цикла, графического API и интерактивного ввода в C+ пока нет. Подробный план реализации — [`docs/roadmap.md`](docs/roadmap.md).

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

- `src/main.rs` — Rust-лексер/парсер C+, IR, CLI и desktop build/run.
- `src/lib.rs` — тот же frontend с IR interpreter для JNI/Android; не отдельный Java parser.
- `backend/main.cpp` — C++17 Singularity backend (IR → Linux x86-64 assembly) и резервный генератор C11.
- `runtime/` — небольшой C runtime для вывода значений.
- `main.cp` — файл по умолчанию для интерактивного запуска из корня проекта.
- `examples/` — примеры `.cp`.
- `app/` — Java Android Playground с JNI-связью на cgui.
- `cgui/` — переносимое GUI-ядро, CMake-сборка и тесты.
- `.github/workflows/builds.yml` — сборки Linux/Windows/macOS/Android/iOS.
- `Agent.md` — исходный замысел C+.
- `docs/language-design.md` — простые принципы языка, планируемая многопоточность и статус возможностей.

## Ограничения и следующие шаги

Это ранний прототип, не полноценная замена C/C++/Rust. Singularity сейчас генерирует native x86-64 assembly для простых программ; `spawn` и неподдерживаемые платформы автоматически идут через C backend с сообщением в терминале. Уже есть начальный `spawn`, но пока нет `.hp`-импортов, C/C++ FFI, `defer`, массивов/срезов, `Option`/`Result`, структур, enum/match, передачи данных/результатов между задачами и Python/ML-моста. C runtime пока включает базовый вывод и потоки через pthread/Win32. cgui — пока переносимый core и API для renderer callbacks, а не готовый набор native drivers; iOS workflow собирает библиотеку, но не приложение. План — развивать язык постепенно и покрывать каждую возможность тестами. Android-приложение запускает поддерживаемый срез C+ через общий Rust frontend и IR interpreter; полный native toolchain, все возможности языка и сборка нескольких файлов на устройстве пока не реализованы.
