# cgui — portable C GUI core

`cgui` is the first built-in cross-platform GUI library for C+. Its public API is C11, so C+ programs and native platform bindings can use the same widget tree on desktop and mobile.

The core owns a small tree of windows, rows, columns, labels, buttons, and text editors. Rendering is delegated through `CguiRenderer` callbacks: Java/Android, Swift/UIKit, desktop, or other native hosts provide the actual controls and event loop. This keeps one UI model independent of any single operating system.

```c
CguiWidget *window = cgui_widget_create(CGUI_WINDOW, "main", "CpH26NY");
CguiWidget *column = cgui_widget_create(CGUI_COLUMN, "body", "");
CguiWidget *title = cgui_widget_create(CGUI_LABEL, "title", "Hello from cgui");
cgui_widget_add(window, column);
cgui_widget_add(column, title);
cgui_render(window, &renderer);
cgui_widget_destroy(window);
```

The repository currently builds and tests the portable core for Linux, Windows, and macOS, links it into the Android app through JNI, and packages an iOS device/simulator XCFramework. Full native renderers for each desktop and iOS toolkit are the next step; the current CpH26NY Android interface is Java and uses the core version bridge.

See [`include/cgui.h`](include/cgui.h) for the API and [`tests/test_cgui.c`](tests/test_cgui.c) for a renderer example.
