package dev.cplus.playground;

import android.app.Activity;
import android.content.res.AssetManager;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.view.MotionEvent;
import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

/** Thin Android host for the native OpenGL ES UI; Java is not used to draw the interface. */
public final class MainActivity extends Activity {
    private static final String UI_FONT_CONFIG = "fonts/ui-font.txt";
    private static final int MAX_SOURCE_BYTES = 16 * 1024 * 1024;

    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final List<CguiBridge.GameEntry> entries = new ArrayList<>();
    private final List<CguiBridge.UiButton> activeButtons = new ArrayList<>();
    private NativeSurface surface;
    private volatile boolean destroyed;
    private volatile boolean controlsMode;
    private volatile String activeSource;
    private volatile String activePath;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().setStatusBarColor(0xff0c111b);
        getWindow().setNavigationBarColor(0xff0c111b);
        surface = new NativeSurface();
        setContentView(surface);
        loadMenu();
    }

    private void loadMenu() {
        worker.execute(() -> {
            try {
                String rootSource = readProjectSource("main.cp");
                List<CguiBridge.GameEntry> loaded = CguiBridge.listGames(rootSource);
                synchronized (entries) {
                    entries.clear();
                    entries.addAll(loaded);
                }
                activePath = "main.cp";
                activeSource = rootSource;
                CguiBridge.ProgramResult mainResult = CguiBridge.runProgram(rootSource, null);
                if (loaded.isEmpty() && mainResult.text.isEmpty() && mainResult.labels.isEmpty() && mainResult.buttons.isEmpty()) {
                    publish("", "main.cp завершился без вывода.", false);
                } else {
                    showProgramResult(mainResult);
                }
            } catch (Exception error) {
                publish("", "Ошибка запуска main.cp: " + error.getMessage(), false);
            }
        });
    }

    private void launch(int index) {
        final CguiBridge.GameEntry entry;
        synchronized (entries) {
            if (index < 0 || index >= entries.size()) return;
            entry = entries.get(index);
        }
        publish(currentTitles(), "Запуск " + entry.sourcePath + "…", false);
        worker.execute(() -> {
            try {
                activePath = entry.sourcePath;
                activeSource = readProjectSource(entry.sourcePath);
                showProgramResult(CguiBridge.runProgram(activeSource, null));
            } catch (Exception error) {
                publish(currentTitles(), "Ошибка чтения " + entry.sourcePath + ": " + error.getMessage(), false);
            }
        });
    }

    private void showProgramResult(CguiBridge.ProgramResult result) {
        StringBuilder display = new StringBuilder();
        for (String label : result.labels) display.append(label).append('\n');
        display.append(result.text);
        if (display.length() > 6000) display.setLength(6000);
        final List<CguiBridge.UiButton> buttons = new ArrayList<>(result.buttons);
        if (!buttons.isEmpty() && activePath != null) {
            if ("main.cp".equals(activePath) && !entries.isEmpty()) buttons.add(new CguiBridge.UiButton("__cplus_games", "Список игр"));
            else if (!"main.cp".equals(activePath)) buttons.add(new CguiBridge.UiButton("__cplus_back", "← Все игры"));
        }
        synchronized (activeButtons) {
            activeButtons.clear();
            activeButtons.addAll(buttons);
        }
        final boolean hasControls = !buttons.isEmpty();
        String titles = hasControls ? joinButtonLabels(buttons) : currentTitles();
        String output = display.length() == 0 ? "Программа завершилась без вывода." : display.toString();
        publish(titles, output, hasControls);
    }

    private static String joinButtonLabels(List<CguiBridge.UiButton> buttons) {
        StringBuilder result = new StringBuilder();
        for (CguiBridge.UiButton button : buttons) {
            if (result.length() > 0) result.append('\n');
            result.append(button.label);
        }
        return result.toString();
    }

    private void handleUiAction(int index) {
        final CguiBridge.UiButton button;
        synchronized (activeButtons) {
            if (index < 0 || index >= activeButtons.size()) return;
            button = activeButtons.get(index);
        }
        if ("__cplus_back".equals(button.id) || "__cplus_games".equals(button.id)) {
            activePath = "main.cp";
            activeSource = null;
            synchronized (activeButtons) { activeButtons.clear(); }
            publish(currentTitles(), "Выбери программу из main.cp.", false);
            return;
        }
        final String source = activeSource;
        if (source == null) return;
        final String labels;
        synchronized (activeButtons) { labels = joinButtonLabels(activeButtons); }
        publish(labels, "Нажата кнопка: " + button.label, true);
        worker.execute(() -> showProgramResult(CguiBridge.runProgram(source, button.id)));
    }

    private String currentTitles() {
        StringBuilder titles = new StringBuilder();
        synchronized (entries) {
            for (CguiBridge.GameEntry entry : entries) {
                if (titles.length() > 0) titles.append('\n');
                titles.append(entry.title);
            }
        }
        return titles.toString();
    }

    private void publish(String titles, String output) { publish(titles, output, false); }

    private void publish(String titles, String output, boolean showControls) {
        if (destroyed) return;
        runOnUiThread(() -> {
            if (destroyed) return;
            controlsMode = showControls;
            GlBridge.nativeSetState(titles, output, showControls ? 1 : 0);
            if (surface != null) surface.requestRender();
        });
    }

    private String readProjectSource(String path) throws Exception {
        Set<String> visited = new HashSet<>();
        Set<String> visiting = new HashSet<>();
        int[] totalBytes = {0};
        return expandProjectSource(normalizeAssetPath(path), visited, visiting, totalBytes);
    }

    private String expandProjectSource(String path, Set<String> visited, Set<String> visiting, int[] totalBytes) throws Exception {
        if (visiting.contains(path)) throw new IllegalArgumentException("обнаружен цикл import: " + path);
        if (!visited.add(path)) return "";
        if (visited.size() > 64) throw new IllegalArgumentException("проект превышает лимит 64 файлов");
        visiting.add(path);
        String source = readAsset(path);
        totalBytes[0] += source.getBytes(StandardCharsets.UTF_8).length;
        if (totalBytes[0] > MAX_SOURCE_BYTES) throw new IllegalArgumentException("суммарный размер проекта превышает 16 МиБ");
        StringBuilder expanded = new StringBuilder();
        String parent = "";
        int slash = path.lastIndexOf('/');
        if (slash >= 0) parent = path.substring(0, slash + 1);
        for (String line : source.split("\\n", -1)) {
            String trimmed = line.trim();
            if (trimmed.startsWith("import") && trimmed.length() > 6 && Character.isWhitespace(trimmed.charAt(6))) {
                String declaration = trimmed.substring(6).trim();
                if (!declaration.startsWith("\"") || declaration.length() < 3) throw new IllegalArgumentException("ожидался путь в кавычках после import");
                int close = declaration.indexOf('"', 1);
                if (close < 0 || !declaration.substring(close + 1).trim().equals(";")) throw new IllegalArgumentException("ожидался import \"path\";");
                String relative = declaration.substring(1, close);
                if (relative.isEmpty() || relative.startsWith("/") || relative.contains("\\") || relative.contains(":") || relative.matches("(^|/)\\.\\.(/|$)")) throw new IllegalArgumentException("путь import должен оставаться внутри проекта");
                String imported = normalizeAssetPath(parent + relative);
                if (!imported.endsWith(".cp") && !imported.endsWith(".hp")) throw new IllegalArgumentException("импортируются только .cp и .hp файлы: " + imported);
                expanded.append(expandProjectSource(imported, visited, visiting, totalBytes));
            } else {
                expanded.append(line).append('\n');
            }
        }
        visiting.remove(path);
        return expanded.toString();
    }

    private static String normalizeAssetPath(String path) {
        if (path == null || path.isEmpty() || path.startsWith("/")) throw new IllegalArgumentException("нужен относительный путь к файлу проекта");
        List<String> segments = new ArrayList<>();
        for (String segment : path.split("/")) {
            if (segment.isEmpty() || segment.equals(".")) continue;
            if (segment.equals("..")) {
                if (segments.isEmpty()) throw new IllegalArgumentException("путь выходит за пределы каталога проекта");
                segments.remove(segments.size() - 1);
            } else segments.add(segment);
        }
        if (segments.isEmpty()) throw new IllegalArgumentException("путь к файлу проекта пуст");
        return String.join("/", segments);
    }

    private String readAsset(String path) throws Exception {
        try (InputStream input = getAssets().open(path);
             ByteArrayOutputStream bytes = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[8192];
            int total = 0;
            int count;
            while ((count = input.read(buffer)) != -1) {
                total += count;
                if (total > MAX_SOURCE_BYTES) throw new IllegalArgumentException("файл превышает лимит 16 МиБ");
                bytes.write(buffer, 0, count);
            }
            return new String(bytes.toByteArray(), StandardCharsets.UTF_8);
        }
    }

    @Override protected void onPause() {
        if (surface != null) surface.onPause();
        super.onPause();
    }

    @Override protected void onResume() {
        super.onResume();
        if (surface != null) surface.onResume();
    }

    @Override protected void onDestroy() {
        destroyed = true;
        worker.shutdownNow();
        super.onDestroy();
    }

    private static String loadFontPath(AssetManager assets) {
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(assets.open(UI_FONT_CONFIG), StandardCharsets.UTF_8))) {
            String path = reader.readLine();
            if (path != null) {
                path = path.trim();
                if (path.startsWith("fonts/") && !path.contains("..") && (path.endsWith(".ttf") || path.endsWith(".otf"))) return path;
            }
        } catch (Exception ignored) { }
        return "fonts/DejaVuSans.ttf";
    }

    private final class NativeSurface extends GLSurfaceView {
        private final NativeRenderer renderer;

        NativeSurface() {
            super(MainActivity.this);
            setEGLContextClientVersion(3);
            renderer = new NativeRenderer(getAssets());
            setRenderer(renderer);
            setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);
            setFocusable(true);
            setFocusableInTouchMode(true);
        }

        @Override public boolean onTouchEvent(MotionEvent event) {
            if (event.getAction() == MotionEvent.ACTION_UP) {
                int selected = GlBridge.nativeTouch(event.getX(), event.getY(), getWidth(), getHeight());
                if (selected >= 0) {
                    if (controlsMode) handleUiAction(selected);
                    else launch(selected);
                }
                return true;
            }
            return true;
        }
    }

    private static final class NativeRenderer implements GLSurfaceView.Renderer {
        private final AssetManager assets;
        private int width;
        private int height;

        NativeRenderer(AssetManager assets) {
            this.assets = assets;
        }

        @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            GlBridge.nativeSurfaceCreated(assets, loadFontPath(assets));
        }

        @Override public void onSurfaceChanged(GL10 gl, int newWidth, int newHeight) {
            width = newWidth;
            height = newHeight;
        }

        @Override public void onDrawFrame(GL10 gl) {
            GlBridge.nativeRender(width, height);
        }
    }
}
