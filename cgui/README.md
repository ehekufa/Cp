# cgui — переносимый GUI API

`cgui` — встроенная библиотека интерфейсов C+ с C11 ABI. Её UI описывается через собственный API — не через Swing, JavaFX или Android XML. Имена `cgui_window`, `cgui_column`, `cgui_label`, `cgui_button`, `cgui_editor` выбраны по знакомому Java-style control API, а сам layout и состояние принадлежат cgui.

```c
CguiWidget *window = cgui_window("main", "CpH26NY", 480, 800);
CguiWidget *column = cgui_column(window, "content");
CguiWidget *title = cgui_label(column, "title", "С Новым годом!");
CguiWidget *run = cgui_button(column, "run", "Запустить код");
CguiWidget *source = cgui_editor(column, "source", "fn main() {}");
cgui_widget_on_click(run, on_run, userdata);
cgui_render(window, &renderer);
cgui_widget_destroy(window);
```

В ядре есть дерево с владением виджетами, row/column layout и иерархический tree-контейнер (пока без встроенного раскрытия/сворачивания), базовые стили, показ/скрытие и enable/disable, события кнопок, редактор текста и platform renderer callbacks. UI описывается один раз; Java/Android, Swift/UIKit, Windows, macOS и Linux hosts должны реализовать тонкий renderer, который отображает этот model на нативные controls.

## Тестовая программа

В [`test/CpH26NY.c`](../test/CpH26NY.c) лежит независимый пример GUI, а [`test/CpH26NY.cp`](../test/CpH26NY.cp) проходит через C+ компилятор. Desktop workflow собирает оба файла и CMake/CTest запускает их при каждой сборке.

```sh
cmake -S test -B build/test
cmake --build build/test
ctest --test-dir build/test --output-on-failure
cargo run -- build test/CpH26NY.cp -o build/cph26ny-test
```

cgui core собирается как библиотека для Linux, Windows, macOS, Android и iOS. Дерево виджетов освобождается рекурсивно через `cgui_widget_destroy`; вызывайте её для корня. Ядро пока не синхронизирует доступ между потоками: изменяйте UI из потока, которому принадлежит renderer, а межпоточные обновления передавайте через очередь host-приложения. В Android APK Java Activity пока ещё формирует экран; callbacks cgui не подключены к визуальным элементам, это отдельная незавершённая часть миграции. iOS CI собирает XCFramework. Полные native renderers и их integration tests для каждой ОС — следующие этапы.
