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
    private NativeSurface surface;
    private volatile boolean destroyed;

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
            String output;
            StringBuilder titles = new StringBuilder();
            try {
                String rootSource = readProjectSource("main.cp");
                List<CguiBridge.GameEntry> loaded = CguiBridge.listGames(rootSource);
                synchronized (entries) {
                    entries.clear();
                    entries.addAll(loaded);
                }
                for (CguiBridge.GameEntry entry : loaded) {
                    if (titles.length() > 0) titles.append('\n');
                    titles.append(entry.title);
                }
                if (loaded.isEmpty()) {
                    output = CguiBridge.runSource(rootSource);
                    if (output.isEmpty()) output = "main.cp завершился без вывода.";
                } else {
                    output = "Автозапуск первой игры из main.cp…";
                }
            } catch (Exception error) {
                output = "Ошибка загрузки main.cp: " + error.getMessage();
            }
            publish(titles.toString(), output);
            launch(0);
        });
    }

    private void launch(int index) {
        final CguiBridge.GameEntry entry;
        synchronized (entries) {
            if (index < 0 || index >= entries.size()) return;
            entry = entries.get(index);
        }
        publish(currentTitles(), "Запуск " + entry.sourcePath + " через C+ runtime…");
        worker.execute(() -> {
            String result;
            try {
                result = CguiBridge.runSource(readProjectSource(entry.sourcePath));
            } catch (Exception error) {
                result = "Ошибка чтения " + entry.sourcePath + ": " + error.getMessage();
            }
            if (result.length() > 6000) result = result.substring(0, 6000) + "\n… вывод сокращён …";
            publish(currentTitles(), result.isEmpty() ? "Программа завершилась без вывода." : result);
        });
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

    private void publish(String titles, String output) {
        if (destroyed) return;
        runOnUiThread(() -> {
            if (destroyed) return;
            GlBridge.nativeSetState(titles, output);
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
                if (selected >= 0) launch(selected);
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
