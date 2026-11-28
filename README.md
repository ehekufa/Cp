# CpH26NY — C+ New Year Edition

CpH26NY — праздничная новогодняя версия open-source прототипа языка C+ (файлы `.cp`, заголовки `.hp`) на MIT. Идея языка описана в [Agent.md](Agent.md), а принципы дизайна и план возможностей — в [docs/language-design.md](docs/language-design.md). Rust-фронтенд разбирает C+, а C++-бэкенд сначала пробует собственный нативный **Singularity backend** (Linux x86-64). Если он не поддерживает программу или сборка не проходит, компилятор сообщает причину и автоматически использует резервный C backend. C runtime предоставляет базовые функции и потоки. Библиотека **cgui** задаёт общую C-интерфейсную модель окон, контейнеров, кнопок и редакторов с рендерингом через platform drivers. Android-приложение CpH26NY написано на Java и связывает cgui core через JNI.

## Быстрый старт: компилятор

Для CLI нужны Rust (edition 2021), C++17-компилятор `c++` и C11-компилятор `cc` (например, clang, GCC или MinGW). Runtime использует pthread на Linux/macOS/Android и Win32 threads на Windows.

```sh
cargo test
cargo run -- check examples/hello.cp
cargo run -- emit-c examples/hello.cp -o examples/hello.c
cargo run -- build examples/hello.cp -o hello
./hello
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

`cp check` выполняет лексический, синтаксический и базовый типовой разбор. `cp emit-c` принудительно использует резервный C backend и сохраняет C-код (для самостоятельной сборки нужны `runtime/cplus_runtime.c`, `-pthread` и include-путь `runtime/`). `cp build` сначала пробует Singularity, а при неподдерживаемой архитектуре/инструкции или сбое компиляции печатает предупреждение и автоматически переключается на C backend. Для сборки бэкенда используется `CXX` (по умолчанию `c++`), для native/C-компиляции — `CC` (по умолчанию `cc`). Между Rust-фронтендом и бэкендами используется версионированный IR `CPLUS_IR_V1`.

## cgui — GUI-библиотека

`cgui/` — отдельное переносимое C11-ядро GUI: модель дерева виджетов и callback-интерфейс для нативного рендерера. Оно собирается для desktop, Android и iOS; см. [`cgui/README.md`](cgui/README.md). Нативные драйверы для всех ОС ещё развиваются: сейчас Android UI остаётся Java, а iOS workflow собирает XCFramework самого cgui core.

## CpH26NY Android APK

Android Studio-проект находится в корне. В новогодней Java-версии есть встроенная ёлка, гирлянда, праздничная тема, редактор кода и Playground-предпросмотр. Предпросмотр локально обрабатывает `print("строка");` и `print(число);` в отдельном потоке; полный компилятор пока запускается отдельно, приложение не является полноценной IDE.

Workflow [builds.yml](.github/workflows/builds.yml) запускает сборки при push, pull request и вручную (`workflow_dispatch`):

- Linux, Windows и macOS: компилятор C+ + библиотека cgui; выполняются тесты и smoke-тест Singularity/C fallback.
- Android: CpH26NY APK с cgui JNI для arm64 и x86-64.
- iOS: `cgui.xcframework` для устройства arm64 и симулятора arm64/x86-64. Это framework библиотеки, пока не готовое iOS-приложение.

Сборки доступны в Actions → запуск workflow → Artifacts (`cph26ny-linux-*`, `cph26ny-windows-*`, `cph26ny-macos-*`, `cph26ny-android-apk`, `cph26ny-ios-cgui-xcframework`).

Для локальной сборки требуется JDK 17, Android SDK и Gradle 8.9:

```sh
gradle --no-daemon :app:assembleDebug
```

APK появится в `app/build/outputs/apk/debug/app-debug.apk`.

## Структура

- `src/main.rs` — Rust-лексер, парсер, базовая проверка типов, генерация IR и CLI.
- `backend/main.cpp` — C++17 Singularity backend (IR → Linux x86-64 assembly) и резервный генератор C11.
- `runtime/` — небольшой C runtime для вывода значений.
- `examples/` — примеры `.cp`.
- `app/` — Java Android Playground с JNI-связью на cgui.
- `cgui/` — переносимое GUI-ядро, CMake-сборка и тесты.
- `.github/workflows/builds.yml` — сборки Linux/Windows/macOS/Android/iOS.
- `Agent.md` — исходный замысел C+.
- `docs/language-design.md` — простые принципы языка, планируемая многопоточность и статус возможностей.

## Ограничения и следующие шаги

Это ранний прототип, не полноценная замена C/C++/Rust. Singularity сейчас генерирует native x86-64 assembly для простых программ; `spawn` и неподдерживаемые платформы автоматически идут через C backend с сообщением в терминале. Уже есть начальный `spawn`, но пока нет `.hp`-импортов, C/C++ FFI, `defer`, массивов/срезов, `Option`/`Result`, структур, enum/match, передачи данных/результатов между задачами и Python/ML-моста. C runtime пока включает базовый вывод и потоки через pthread/Win32. cgui — пока переносимый core и API для renderer callbacks, а не готовый набор native drivers; iOS workflow собирает библиотеку, но не приложение. План — развивать язык постепенно и покрывать каждую возможность тестами. Android Playground сейчас демонстрирует идею приложения, а не компиляцию всего языка на устройстве.
