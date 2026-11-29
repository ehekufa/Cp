package dev.cplus.playground;

import android.app.Activity;
import android.content.Intent;
import android.content.res.AssetManager;
import android.content.res.AssetFileDescriptor;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.media.MediaPlayer;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.MotionEvent;
import android.view.Gravity;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.GridLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.HashMap;
import java.util.Map;
import java.util.List;
import java.util.Set;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

/** Android host for C+ 3D games and the native OpenGL ES renderer. */
public final class MainActivity extends Activity {
    private static final int MAX_SOURCE_BYTES = 16 * 1024 * 1024;

    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final List<CguiBridge.GameEntry> entries = new ArrayList<>();
    private final List<CguiBridge.UiButton> activeButtons = new ArrayList<>();
    private final Map<String, JoystickView> joystickViews = new HashMap<>();
    private NativeSurface surface;
    private FrameLayout rootLayout;
    private LinearLayout game3dOverlay;
    private GridLayout game3dControls;
    private TextView game3dStatus;
    private volatile boolean scene3dActive;
    private volatile long scene3dTickIntervalMs = 800;
    private final Handler mainHandler = new Handler(Looper.getMainLooper());
    private volatile boolean activityVisible;
    private final Runnable scene3dTicker = new Runnable() {
        @Override public void run() {
            if (!scene3dActive || !activityVisible || destroyed || activeSource == null) return;
            worker.execute(() -> {
                if (!scene3dActive || !activityVisible || destroyed) return;
                CguiBridge.ProgramResult result = CguiBridge.runProgram(activeSource, "__cplus_tick");
                showProgramResult(result);
                if (scene3dActive && activityVisible && !destroyed) mainHandler.postDelayed(this, scene3dTickIntervalMs);
            });
        }
    };
    private volatile boolean snakeMode;
    private MediaPlayer musicPlayer;
    private final List<MediaPlayer> soundPlayers = new ArrayList<>();
    private volatile boolean destroyed;
    private volatile boolean controlsMode;
    private volatile String activeSource;
    private volatile String activePath;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().getDecorView().setSystemUiVisibility(
                android.view.View.SYSTEM_UI_FLAG_LAYOUT_STABLE |
                android.view.View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN |
                android.view.View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION |
                android.view.View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
                android.view.View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
        surface = new NativeSurface();
        rootLayout = new FrameLayout(this);
        rootLayout.addView(surface, new FrameLayout.LayoutParams(FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));
        Button pixelStudio = new Button(this);
        pixelStudio.setText("Pixel Art");
        pixelStudio.setTextSize(12);
        pixelStudio.setAllCaps(false);
        pixelStudio.setElevation(dp(6));
        FrameLayout.LayoutParams studioLayout = new FrameLayout.LayoutParams(FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT, Gravity.TOP | Gravity.END);
        studioLayout.topMargin = dp(14);
        studioLayout.rightMargin = dp(12);
        rootLayout.addView(pixelStudio, studioLayout);
        pixelStudio.setOnClickListener(view -> startActivity(new Intent(this, PixelStudioActivity.class)));
        game3dOverlay = new LinearLayout(this);
        game3dOverlay.setOrientation(LinearLayout.VERTICAL);
        game3dOverlay.setPadding(dp(12), dp(8), dp(12), dp(8));
        game3dOverlay.setBackgroundColor(0xb8201824);
        game3dStatus = new TextView(this);
        game3dStatus.setTextColor(0xffffffff);
        game3dStatus.setTextSize(14);
        game3dStatus.setGravity(Gravity.CENTER);
        game3dOverlay.addView(game3dStatus, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT));
        game3dControls = new GridLayout(this);
        game3dControls.setColumnCount(3);
        game3dControls.setAlignmentMode(GridLayout.ALIGN_BOUNDS);
        game3dOverlay.addView(game3dControls, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT));
        FrameLayout.LayoutParams controlsLayout = new FrameLayout.LayoutParams(FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT, Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
        controlsLayout.bottomMargin = dp(22);
        rootLayout.addView(game3dOverlay, controlsLayout);
        game3dOverlay.setVisibility(android.view.View.GONE);
        setContentView(rootLayout);
        surface.setOnApplyWindowInsetsListener((view, insets) -> {
            int top = insets.getSystemWindowInsetTop();
            int bottom = insets.getSystemWindowInsetBottom();
            if (android.os.Build.VERSION.SDK_INT >= 28 && insets.getDisplayCutout() != null) {
                top = Math.max(top, insets.getDisplayCutout().getSafeInsetTop());
                bottom = Math.max(bottom, insets.getDisplayCutout().getSafeInsetBottom());
            }
            GlBridge.nativeSetSafeInsets(top, bottom);
            surface.requestRender();
            return insets;
        });
        surface.requestApplyInsets();
        applySystemTheme();
        launchDefaultGameAtStartup();
    }

    private int dp(int value) { return (int) (value * getResources().getDisplayMetrics().density + 0.5f); }

    private void applySystemTheme() {
        int nightMode = getResources().getConfiguration().uiMode
                & android.content.res.Configuration.UI_MODE_NIGHT_MASK;
        boolean dark = nightMode == android.content.res.Configuration.UI_MODE_NIGHT_YES;
        GlBridge.nativeSetSystemDarkTheme(dark);
        int systemUi = android.view.View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                | android.view.View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | android.view.View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                | android.view.View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | android.view.View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY;
        if (!dark) {
            systemUi |= android.view.View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR;
            if (android.os.Build.VERSION.SDK_INT >= 26)
                systemUi |= android.view.View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR;
        }
        getWindow().getDecorView().setSystemUiVisibility(systemUi);
        getWindow().setStatusBarColor(dark ? 0xff18121f : 0xfff3edf7);
        getWindow().setNavigationBarColor(dark ? 0xff120d18 : 0xfff3edf7);
    }

    private void launchDefaultGameAtStartup() {
        worker.execute(() -> {
            try {
                activePath = "test/capsule_shooter.cp";
                activeSource = readProjectSource(activePath);
                showProgramResult(CguiBridge.runProgram(activeSource, null));
            } catch (Exception error) {
                publish("", "Ошибка запуска Capsule Clash: " + error.getMessage(), false);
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
        boolean had3dScene = scene3dActive;
        scene3dActive = result.sceneWidth > 0 && result.sceneHeight > 0 && result.sceneDepth > 0;
        scene3dTickIntervalMs = result.hasCamera3d ? 180 : 800;
        if (!scene3dActive) mainHandler.removeCallbacks(scene3dTicker);
        else if (!had3dScene && activityVisible) mainHandler.postDelayed(scene3dTicker, scene3dTickIntervalMs);
        if (result.launchSnake) {
            runOnUiThread(this::showSnakeGame);
            return;
        }
        runOnUiThread(() -> {
            showNativeSurface();
            if (scene3dActive) {
                if (!had3dScene) surface.setNewYearScene(null);
                surface.set3dScene(result.sceneWidth, result.sceneHeight, result.sceneDepth, result.boxes3d, result.hasCamera3d, result.cameraX, result.cameraY, result.cameraZ, result.cameraYaw);
                configure3dControls(result.buttons);
                configureJoysticks(result.joysticks);
                game3dOverlay.setVisibility(android.view.View.VISIBLE);
            } else {
                surface.setNewYearScene(result.newYearScene);
                surface.set3dScene(0, 0, 0, new ArrayList<>(), false, 0, 0, 0, 0);
                game3dOverlay.setVisibility(android.view.View.GONE);
                configureJoysticks(new ArrayList<>());
            }
        });
        StringBuilder display = new StringBuilder();
        for (String label : result.labels) display.append(label).append('\n');
        display.append(result.text);
        if (display.length() > 6000) display.setLength(6000);
        final List<CguiBridge.UiButton> buttons = new ArrayList<>(result.buttons);
        synchronized (activeButtons) {
            activeButtons.clear();
            activeButtons.addAll(buttons);
        }
        final boolean hasControls = !buttons.isEmpty();
        String titles = hasControls ? joinButtonLabels(buttons) : currentTitles();
        String output = display.length() == 0 ? "Программа завершилась без вывода." : display.toString();
        List<RenderedImage> renderedImages = decodeImages(result.images);
        RenderedImage pixelArt = decodePixelRects(result.pixelRects);
        if (pixelArt != null) renderedImages.add(pixelArt);
        if (surface != null) surface.setImages(renderedImages);
        if (scene3dActive) {
            String status = display.toString();
            runOnUiThread(() -> { if (game3dStatus != null) game3dStatus.setText(status); });
        }
        runOnUiThread(() -> {
            if (destroyed) return;
            for (CguiBridge.AudioCommand command : result.audio) playAudio(command);
        });
        publish(titles, output, hasControls);
    }

    private void configure3dControls(List<CguiBridge.UiButton> buttons) {
        game3dControls.removeAllViews();
        game3dControls.setColumnCount(3);
        for (CguiBridge.UiButton item : buttons) {
            Button button = new Button(this);
            button.setText(item.label);
            button.setTextSize(12);
            boolean compact = "fire".equals(item.id) || "jump".equals(item.id);
            button.setMinWidth(dp(compact ? 52 : 68));
            button.setMinHeight(dp(40));
            GridLayout.LayoutParams params = new GridLayout.LayoutParams();
            params.width = dp("fire".equals(item.id) ? 56 : "jump".equals(item.id) ? 64 : 92);
            params.height = dp(compact ? 42 : 48);
            params.setMargins(dp(3), dp(2), dp(3), dp(2));
            game3dControls.addView(button, params);
            button.setOnClickListener(view -> {
                String source = activeSource;
                if (source != null) worker.execute(() -> showProgramResult(CguiBridge.runProgram(source, item.id)));
            });
        }
    }

    private void configureJoysticks(List<CguiBridge.JoystickCommand> commands) {
        Set<String> keep = new HashSet<>();
        for (CguiBridge.JoystickCommand command : commands) {
            keep.add(command.id);
            JoystickView view = joystickViews.get(command.id);
            if (view == null) {
                view = new JoystickView(command);
                joystickViews.put(command.id, view);
                rootLayout.addView(view);
            } else view.update(command);
            FrameLayout.LayoutParams params = new FrameLayout.LayoutParams(dp(command.size), dp(command.size));
            float density = getResources().getDisplayMetrics().density;
            float logicalWidth = (rootLayout.getWidth() > 0 ? rootLayout.getWidth() : getResources().getDisplayMetrics().widthPixels) / density;
            float logicalHeight = (rootLayout.getHeight() > 0 ? rootLayout.getHeight() : getResources().getDisplayMetrics().heightPixels) / density;
            params.leftMargin = dp(Math.round(logicalWidth * command.x / 1000f) - command.size / 2);
            params.topMargin = dp(Math.round(logicalHeight * command.y / 1000f) - command.size / 2);
            view.setLayoutParams(params);
            view.setVisibility(android.view.View.VISIBLE);
        }
        for (Map.Entry<String, JoystickView> entry : joystickViews.entrySet()) {
            if (!keep.contains(entry.getKey())) entry.getValue().setVisibility(android.view.View.GONE);
        }
    }

    private String joystickEvent(String id, int x, int y, boolean active) {
        byte[] bytes = id.getBytes(StandardCharsets.UTF_8);
        StringBuilder hex = new StringBuilder(bytes.length * 2);
        for (byte value : bytes) hex.append(String.format(java.util.Locale.ROOT, "%02x", value & 255));
        return "__cplus_joy__:" + hex + ":" + x + ":" + y + ":" + (active ? "1" : "0");
    }

    private final class JoystickView extends android.view.View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private CguiBridge.JoystickCommand command;
        private int lastX = Integer.MIN_VALUE, lastY = Integer.MIN_VALUE;
        private float knobX, knobY;
        JoystickView(CguiBridge.JoystickCommand command) { super(MainActivity.this); this.command = command; setClickable(true); }
        void update(CguiBridge.JoystickCommand value) { command = value; invalidate(); }
        @Override protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            float cx = getWidth() * 0.5f, cy = getHeight() * 0.5f, radius = Math.min(cx, cy) * 0.88f;
            paint.setColor(0x99507096); canvas.drawCircle(cx, cy, radius, paint);
            paint.setStyle(Paint.Style.STROKE); paint.setStrokeWidth(dp(2)); paint.setColor(0xffb4cee8); canvas.drawCircle(cx, cy, radius, paint);
            paint.setStyle(Paint.Style.FILL); paint.setColor(0xff70b9ff); canvas.drawCircle(cx + knobX * radius, cy - knobY * radius, radius * 0.34f, paint);
        }
        private boolean send(MotionEvent event, boolean active) {
            float radius = Math.max(1f, Math.min(getWidth(), getHeight()) * 0.44f);
            float dx = active ? event.getX() - getWidth() * .5f : 0f;
            float dy = active ? event.getY() - getHeight() * .5f : 0f;
            float distance = (float)Math.sqrt(dx * dx + dy * dy);
            if (distance > radius) { dx *= radius / distance; dy *= radius / distance; }
            int x = active ? Math.round(dx / radius * 100f) : 0;
            int y = active ? Math.round(-dy / radius * 100f) : 0;
            knobX = x / 100f; knobY = y / 100f;
            invalidate();
            if (active && Math.abs(x - lastX) < 3 && Math.abs(y - lastY) < 3) return true;
            lastX = x; lastY = y;
            String source = activeSource;
            if (source != null) worker.execute(() -> showProgramResult(CguiBridge.runProgram(source, joystickEvent(command.id, x, y, active))));
            return true;
        }
        @Override public boolean onTouchEvent(MotionEvent event) {
            if (event.getAction() == MotionEvent.ACTION_DOWN || event.getAction() == MotionEvent.ACTION_MOVE) return send(event, true);
            if (event.getAction() == MotionEvent.ACTION_UP || event.getAction() == MotionEvent.ACTION_CANCEL) { send(event, false); return true; }
            return true;
        }
    }

    private void showSnakeGame() {
        if (destroyed) return;
        scene3dActive = false;
        mainHandler.removeCallbacks(scene3dTicker);
        if (game3dOverlay != null) game3dOverlay.setVisibility(android.view.View.GONE);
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

    private RenderedImage decodePixelRects(List<CguiBridge.PixelRectCommand> commands) {
        if (commands.isEmpty()) return null;
        int minX = Integer.MAX_VALUE, minY = Integer.MAX_VALUE;
        int maxX = Integer.MIN_VALUE, maxY = Integer.MIN_VALUE;
        for (CguiBridge.PixelRectCommand rect : commands) {
            minX = Math.min(minX, rect.x); minY = Math.min(minY, rect.y);
            maxX = Math.max(maxX, rect.x + rect.width); maxY = Math.max(maxY, rect.y + rect.height);
        }
        int width = maxX - minX, height = maxY - minY;
        long area = (long) width * height;
        if (width <= 0 || height <= 0 || width > 4096 || height > 4096 || area > 4L * 1024 * 1024) {
            android.util.Log.w("CpH26NY", "Pixel art exceeds the 4M-pixel render limit");
            return null;
        }
        int[] argb = new int[(int) area];
        for (CguiBridge.PixelRectCommand rect : commands) {
            int color = 0xff000000 | rect.color;
            int left = rect.x - minX, top = rect.y - minY;
            for (int row = 0; row < rect.height; row++) {
                int start = (top + row) * width + left;
                java.util.Arrays.fill(argb, start, start + rect.width, color);
            }
        }
        return new RenderedImage("<pixel-art>", minX, minY, width, height, width, height, argb, true);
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
        final boolean nearestFilter;
        RenderedImage(String path, int x, int y, int width, int height, int bitmapWidth, int bitmapHeight, int[] argbPixels) {
            this(path, x, y, width, height, bitmapWidth, bitmapHeight, argbPixels, false);
        }
        RenderedImage(String path, int x, int y, int width, int height, int bitmapWidth, int bitmapHeight, int[] argbPixels, boolean nearestFilter) {
            this.path = path; this.x = x; this.y = y; this.width = width; this.height = height;
            this.bitmapWidth = bitmapWidth; this.bitmapHeight = bitmapHeight; this.argbPixels = argbPixels; this.nearestFilter = nearestFilter;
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
            GlBridge.nativeSetTab(0);
            GlBridge.nativeSetFilter(0);
            publish(currentTitles(), "Каталог main.cp. Выбери программу.", false);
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
                String imported = normalizeAssetPath(relative.startsWith("include/") ? relative : parent + relative);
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
        activityVisible = false;
        mainHandler.removeCallbacks(scene3dTicker);
        if (surface != null) surface.onPause();
        super.onPause();
    }

    @Override protected void onResume() {
        super.onResume();
        activityVisible = true;
        if (scene3dActive) mainHandler.postDelayed(scene3dTicker, scene3dTickIntervalMs);
        if (surface != null) surface.onResume();
    }

    @Override protected void onDestroy() {
        destroyed = true;
        mainHandler.removeCallbacks(scene3dTicker);
        worker.shutdownNow();
        releasePlayer(musicPlayer);
        musicPlayer = null;
        for (MediaPlayer player : new ArrayList<>(soundPlayers)) releasePlayer(player);
        soundPlayers.clear();
        super.onDestroy();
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

        void set3dScene(int width, int height, int depth, List<CguiBridge.Box3DCommand> boxes,
                        boolean hasCamera, int cameraX, int cameraY, int cameraZ, int cameraYaw) {
            int[] packed = new int[boxes.size() * 7];
            for (int i = 0; i < boxes.size(); i++) {
                CguiBridge.Box3DCommand box = boxes.get(i);
                int at = i * 7;
                packed[at] = box.x; packed[at + 1] = box.y; packed[at + 2] = box.z;
                packed[at + 3] = box.width; packed[at + 4] = box.height; packed[at + 5] = box.depth; packed[at + 6] = box.color;
            }
            queueEvent(() -> {
                GlBridge.nativeSetScene3d(width, height, depth, packed);
                GlBridge.nativeSetCamera3d(hasCamera ? 1 : 0, cameraX, cameraY, cameraZ, cameraYaw);
            });
            if (hasCamera) setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
            requestRender();
        }

        void setNewYearScene(CguiBridge.NewYearScene scene) {
            int[] config = new int[14];
            boolean animate = false;
            if (scene != null) {
                config[0] = 1; config[1] = scene.treeX; config[2] = scene.treeY;
                config[3] = scene.treeWidth; config[4] = scene.treeHeight; config[5] = scene.treeTiers;
                config[6] = scene.branchSnow ? 1 : 0; config[7] = scene.star ? 1 : 0;
                config[8] = scene.lightCount; config[9] = scene.blinkLights ? 1 : 0;
                config[10] = scene.snowCount; config[11] = scene.snowSpeed;
                config[12] = scene.drawTree ? 1 : 0; config[13] = scene.drawSnow ? 1 : 0;
                animate = scene.drawSnow && scene.snowCount > 0 || scene.drawTree && scene.blinkLights && scene.lightCount > 0;
            }
            final int[] settings = config;
            queueEvent(() -> GlBridge.nativeSetNewYear(settings));
            setRenderMode(animate ? GLSurfaceView.RENDERMODE_CONTINUOUSLY : GLSurfaceView.RENDERMODE_WHEN_DIRTY);
            requestRender();
        }

        @Override public boolean onTouchEvent(MotionEvent event) {
            if (event.getActionMasked() == MotionEvent.ACTION_DOWN) {
                touchStartX = event.getX();
                touchStartY = event.getY();
            }
            if (snakeMode) {
                GlBridge.nativeGameTouch(event.getActionMasked(), event.getX(), event.getY(), getWidth(), getHeight());
                requestRender();
                return true;
            }
            if (scene3dActive) return true;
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
                } else if (selected == 200) {
                    launch(0);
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
                        image.bitmapWidth, image.bitmapHeight, image.argbPixels, image.nearestFilter);
                if (result != 0) android.util.Log.w("CpH26NY", "Native GL rejected image asset " + image.path);
            }
        }

        @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            GlBridge.nativeSurfaceCreated(assets);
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
