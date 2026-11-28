package dev.cplus.playground;

import android.app.Activity;
import android.content.res.AssetManager;
import android.content.res.AssetFileDescriptor;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.media.MediaPlayer;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.content.Context;
import android.widget.EditText;
import android.widget.FrameLayout;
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

/** Android host for the C+ catalog, native UI bridge, media assets, and reference Snake game. */
public final class MainActivity extends Activity {
    private static final String UI_FONT_CONFIG = "fonts/ui-font.txt";
    private static final int MAX_SOURCE_BYTES = 16 * 1024 * 1024;

    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final Handler uiHandler = new Handler(Looper.getMainLooper());
    private final Runnable demoPulse = new Runnable() {
        @Override public void run() {
            if (destroyed) return;
            if (surface != null) surface.requestRender();
            uiHandler.postDelayed(this, 1500L);
        }
    };
    private final List<CguiBridge.GameEntry> entries = new ArrayList<>();
    private final List<CguiBridge.UiButton> activeButtons = new ArrayList<>();
    private NativeSurface surface;
    private EditText imeField;
    private volatile String mainSource;
    private volatile boolean snakeMode;
    private MediaPlayer musicPlayer;
    private final List<MediaPlayer> soundPlayers = new ArrayList<>();
    private volatile boolean destroyed;
    private volatile boolean controlsMode;
    private volatile String activeSource;
    private volatile String activePath;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().setStatusBarColor(0xff0c111b);
        getWindow().setNavigationBarColor(0xff0c111b);
        surface = new NativeSurface();
        FrameLayout host = new FrameLayout(this);
        host.addView(surface, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));
        imeField = new EditText(this);
        imeField.setSingleLine(true);
        imeField.setAlpha(0.01f);
        imeField.setImeOptions(EditorInfo.IME_ACTION_DONE);
        imeField.setInputType(android.text.InputType.TYPE_CLASS_TEXT | android.text.InputType.TYPE_TEXT_FLAG_CAP_SENTENCES);
        FrameLayout.LayoutParams imeParams = new FrameLayout.LayoutParams(1, 1, Gravity.BOTTOM | Gravity.START);
        host.addView(imeField, imeParams);
        imeField.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int start, int count, int after) { }
            @Override public void onTextChanged(CharSequence s, int start, int before, int count) {
                GlBridge.nativeSetDemoInput(s.toString());
                if (surface != null) surface.requestRender();
            }
            @Override public void afterTextChanged(Editable s) { }
        });
        imeField.setOnEditorActionListener((view, action, event) -> {
            if (action == EditorInfo.IME_ACTION_DONE) {
                ((InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(imeField.getWindowToken(), 0);
                surface.requestFocus();
                return true;
            }
            return false;
        });
        setContentView(host);
        surface.requestFocus();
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
                mainSource = rootSource;
                if (!loaded.isEmpty()) {
                    runOnUiThread(() -> {
                        GlBridge.nativeSetTab(0);
                        GlBridge.nativeSetFilter(0);
                        publish(currentTitles(), "Каталог main.cp готов. Выбери программу.", false);
                    });
                    return;
                }
                CguiBridge.ProgramResult mainResult = CguiBridge.runProgram(rootSource, null);
                showProgramResult(mainResult);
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
        if (result.launchSnake) {
            runOnUiThread(this::showSnakeGame);
            return;
        }
        runOnUiThread(this::showNativeSurface);
        StringBuilder display = new StringBuilder();
        for (String label : result.labels) display.append(label).append('\n');
        display.append(result.text);
        if (display.length() > 6000) display.setLength(6000);
        final List<CguiBridge.UiButton> buttons = new ArrayList<>(result.buttons);
        if (activePath != null) {
            if ("main.cp".equals(activePath) && !buttons.isEmpty() && !entries.isEmpty()) buttons.add(new CguiBridge.UiButton("__cplus_games", "Список игр"));
            else if (!"main.cp".equals(activePath)) buttons.add(new CguiBridge.UiButton("__cplus_back", "← Все игры"));
        }
        synchronized (activeButtons) {
            activeButtons.clear();
            activeButtons.addAll(buttons);
        }
        final boolean hasControls = !buttons.isEmpty();
        String titles = hasControls ? joinButtonLabels(buttons) : currentTitles();
        String output = display.length() == 0 ? "Программа завершилась без вывода." : display.toString();
        List<RenderedImage> renderedImages = decodeImages(result.images);
        if (surface != null) surface.setImages(renderedImages);
        runOnUiThread(() -> {
            if (destroyed) return;
            for (CguiBridge.AudioCommand command : result.audio) playAudio(command);
        });
        publish(titles, output, hasControls);
    }

    private void showSnakeGame() {
        if (destroyed) return;
        snakeMode = true;
        GlBridge.nativeSetGameMode(true);
        surface.setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        surface.requestRender();
    }

    private void showNativeSurface() {
        if (destroyed) return;
        snakeMode = false;
        GlBridge.nativeSetGameMode(false);
        surface.setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);
        surface.requestRender();
    }

    private void openGameList() {
        if (mainSource == null) return;
        showNativeSurface();
        activePath = "main.cp";
        activeSource = mainSource;
        synchronized (activeButtons) { activeButtons.clear(); }
        GlBridge.nativeSetTab(1);
        GlBridge.nativeSetFilter(0);
        publish(currentTitles(), "Каталог main.cp готов. Выбери программу.", false);
    }

    private List<RenderedImage> decodeImages(List<CguiBridge.ImageCommand> commands) {
        List<RenderedImage> decoded = new ArrayList<>();
        long totalPixels = 0;
        for (CguiBridge.ImageCommand command : commands) {
            try (InputStream input = getAssets().open(command.path)) {
                BitmapFactory.Options bounds = new BitmapFactory.Options();
                bounds.inJustDecodeBounds = true;
                BitmapFactory.decodeStream(input, null, bounds);
                if (bounds.outWidth <= 0 || bounds.outHeight <= 0 || bounds.outWidth > 8192 || bounds.outHeight > 8192) {
                    throw new IllegalArgumentException("размер изображения должен быть не больше 8192×8192");
                }
                totalPixels += (long) bounds.outWidth * bounds.outHeight;
                if (totalPixels > 16L * 1024 * 1024) throw new IllegalArgumentException("изображения в кадре превышают лимит 16 мегапикселей");
                Bitmap bitmap;
                try (InputStream pixels = getAssets().open(command.path)) { bitmap = BitmapFactory.decodeStream(pixels); }
                if (bitmap == null) throw new IllegalArgumentException("формат изображения не поддерживается Android");
                int[] argb = new int[bitmap.getWidth() * bitmap.getHeight()];
                bitmap.getPixels(argb, 0, bitmap.getWidth(), 0, 0, bitmap.getWidth(), bitmap.getHeight());
                decoded.add(new RenderedImage(command.path, command.x, command.y, command.width, command.height, bitmap.getWidth(), bitmap.getHeight(), argb));
                bitmap.recycle();
            } catch (Exception error) {
                android.util.Log.w("CpH26NY", "Unable to load image asset " + command.path, error);
            }
        }
        return decoded;
    }

    private void playAudio(CguiBridge.AudioCommand command) {
        if ("STOP_MUSIC".equals(command.kind)) {
            releasePlayer(musicPlayer);
            musicPlayer = null;
            return;
        }
        if ("MUSIC".equals(command.kind)) {
            releasePlayer(musicPlayer);
            musicPlayer = createPlayer(command.path, true, null);
        } else {
            final MediaPlayer[] holder = new MediaPlayer[1];
            MediaPlayer player = createPlayer(command.path, false, () -> soundPlayers.remove(holder[0]));
            holder[0] = player;
            if (player != null) soundPlayers.add(player);
        }
    }

    private MediaPlayer createPlayer(String path, boolean looping, Runnable completed) {
        MediaPlayer player = new MediaPlayer();
        try (AssetFileDescriptor asset = getAssets().openFd(path)) {
            player.setDataSource(asset.getFileDescriptor(), asset.getStartOffset(), asset.getLength());
            player.setLooping(looping);
            if (completed != null) player.setOnCompletionListener(done -> { completed.run(); releasePlayer(done); });
            player.setOnErrorListener((failed, what, extra) -> { if (completed != null) completed.run(); releasePlayer(failed); return true; });
            player.setOnPreparedListener(MediaPlayer::start);
            player.prepareAsync();
            return player;
        } catch (Exception error) {
            releasePlayer(player);
            android.util.Log.w("CpH26NY", "Unable to play audio asset " + path, error);
            return null;
        }
    }

    private static void releasePlayer(MediaPlayer player) {
        if (player == null) return;
        try { player.stop(); } catch (IllegalStateException ignored) { }
        try { player.release(); } catch (RuntimeException ignored) { }
    }

    private static final class RenderedImage {
        final String path;
        final int x, y, width, height, bitmapWidth, bitmapHeight;
        final int[] argbPixels;
        RenderedImage(String path, int x, int y, int width, int height, int bitmapWidth, int bitmapHeight, int[] argbPixels) {
            this.path = path; this.x = x; this.y = y; this.width = width; this.height = height;
            this.bitmapWidth = bitmapWidth; this.bitmapHeight = bitmapHeight; this.argbPixels = argbPixels;
        }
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
            GlBridge.nativeSetTab(1);
            GlBridge.nativeSetFilter(0);
            publish(currentTitles(), "Каталог main.cp готов. Выбери программу.", false);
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
                titles.append(entry.title).append('\t').append(entry.sourcePath);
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
        uiHandler.removeCallbacks(demoPulse);
        if (surface != null) surface.onPause();
        super.onPause();
    }

    @Override protected void onResume() {
        super.onResume();
        if (surface != null) surface.onResume();
        uiHandler.removeCallbacks(demoPulse);
        uiHandler.postDelayed(demoPulse, 1500L);
    }

    @Override protected void onDestroy() {
        destroyed = true;
        uiHandler.removeCallbacks(demoPulse);
        worker.shutdownNow();
        releasePlayer(musicPlayer);
        musicPlayer = null;
        for (MediaPlayer player : new ArrayList<>(soundPlayers)) releasePlayer(player);
        soundPlayers.clear();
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
        private float touchStartX;
        private float touchStartY;

        NativeSurface() {
            super(MainActivity.this);
            setEGLContextClientVersion(3);
            setPreserveEGLContextOnPause(true);
            renderer = new NativeRenderer(getAssets());
            setRenderer(renderer);
            setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);
            setFocusable(true);
            setFocusableInTouchMode(true);
        }

        void setImages(List<RenderedImage> images) {
            renderer.setImages(images);
            queueEvent(renderer::uploadImages);
            requestRender();
        }

        @Override public boolean onTouchEvent(MotionEvent event) {
            if (event.getActionMasked() == MotionEvent.ACTION_DOWN) {
                touchStartX = event.getX();
                touchStartY = event.getY();
            }
            if (snakeMode) {
                int result = GlBridge.nativeGameTouch(event.getActionMasked(), event.getX(), event.getY(), getWidth(), getHeight());
                if (result == -2) openGameList();
                requestRender();
                return true;
            }
            if (event.getAction() == MotionEvent.ACTION_UP) {
                float deltaY = touchStartY - event.getY();
                float deltaX = touchStartX - event.getX();
                if (Math.abs(deltaY) > 28f && Math.abs(deltaY) > Math.abs(deltaX)) {
                    GlBridge.nativeScroll(deltaY, getWidth(), getHeight());
                    requestRender();
                    return true;
                }
                int selected = GlBridge.nativeTouch(event.getX(), event.getY(), getWidth(), getHeight());
                if (selected >= 100 && selected <= 102) {
                    GlBridge.nativeSetTab(selected - 100);
                    requestRender();
                } else if (selected >= 300 && selected <= 302) {
                    GlBridge.nativeSetFilter(selected - 300);
                    requestRender();
                } else if (selected == 210) {
                    GlBridge.nativeToggleTheme();
                    requestRender();
                } else if (selected == 200) {
                    launch(0);
                } else if (selected == 454) {
                    imeField.requestFocus();
                    ((InputMethodManager) getSystemService(Context.INPUT_METHOD_SERVICE)).showSoftInput(imeField, InputMethodManager.SHOW_IMPLICIT);
                } else if (selected == 447) {
                    String sentState = GlBridge.nativeGetDemoInput();
                    if (!imeField.getText().toString().equals(sentState)) imeField.setText(sentState);
                    requestRender();
                } else if (selected == 443) {
                    String restored = GlBridge.nativeGetDemoInput();
                    if (!imeField.getText().toString().equals(restored)) imeField.setText(restored);
                    requestRender();
                } else if (selected >= 400 && selected < 500) {
                    requestRender();
                } else if (selected >= 0) {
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
        private volatile List<RenderedImage> images = new ArrayList<>();

        NativeRenderer(AssetManager assets) {
            this.assets = assets;
        }

        void setImages(List<RenderedImage> next) { images = new ArrayList<>(next); }

        void uploadImages() {
            GlBridge.nativeClearImages();
            for (RenderedImage image : images) {
                int result = GlBridge.nativeSetImage(image.x, image.y, image.width, image.height,
                        image.bitmapWidth, image.bitmapHeight, image.argbPixels);
                if (result != 0) android.util.Log.w("CpH26NY", "Native GL rejected image asset " + image.path);
            }
        }

        @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            GlBridge.nativeSurfaceCreated(assets, loadFontPath(assets));
            uploadImages();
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
