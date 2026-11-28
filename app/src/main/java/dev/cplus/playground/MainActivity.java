package dev.cplus.playground;

import android.app.Activity;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.view.MotionEvent;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

/** Thin Android host for the native OpenGL ES UI; Java is not used to draw the interface. */
public final class MainActivity extends Activity {
    private static final int ATLAS_COLUMNS = 32;
    private static final int CELL_WIDTH = 32;
    private static final int CELL_HEIGHT = 40;
    private static final int ATLAS_WIDTH = ATLAS_COLUMNS * CELL_WIDTH;
    private static final int ATLAS_HEIGHT = 960;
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
                List<CguiBridge.GameEntry> loaded = CguiBridge.listGames(readAsset("main.cp"));
                synchronized (entries) {
                    entries.clear();
                    entries.addAll(loaded);
                }
                for (CguiBridge.GameEntry entry : loaded) {
                    if (titles.length() > 0) titles.append('\n');
                    titles.append(entry.title);
                }
                output = loaded.isEmpty() ? "В main.cp пока нет пунктов game(...)." : "Выбери программу, чтобы запустить её C+ код.";
            } catch (Exception error) {
                output = "Ошибка загрузки main.cp: " + error.getMessage();
            }
            publish(titles.toString(), output);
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
                result = CguiBridge.runSource(readAsset(entry.sourcePath));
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

    private static int[] buildFontAtlas() {
        Bitmap bitmap = Bitmap.createBitmap(ATLAS_WIDTH, ATLAS_HEIGHT, Bitmap.Config.ARGB_8888);
        Canvas canvas = new Canvas(bitmap);
        Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.SUBPIXEL_TEXT_FLAG);
        paint.setColor(0xffffffff);
        paint.setTypeface(Typeface.create("sans-serif", Typeface.NORMAL));
        paint.setTextSize(27.0f);
        for (int index = 0; index < 703; index++) {
            final int codePoint;
            if (index < 95) codePoint = 32 + index;
            else if (index < 191) codePoint = 0x00a0 + index - 95;
            else if (index < 447) codePoint = 0x0400 + index - 191;
            else codePoint = 0x2500 + index - 447;
            String glyph = new String(Character.toChars(codePoint));
            float x = (index % ATLAS_COLUMNS) * CELL_WIDTH;
            float y = (index / ATLAS_COLUMNS) * CELL_HEIGHT;
            float centeredX = x + (CELL_WIDTH - paint.measureText(glyph)) * 0.5f;
            canvas.drawText(glyph, centeredX, y + 31.0f, paint);
        }
        int[] pixels = new int[ATLAS_WIDTH * ATLAS_HEIGHT];
        bitmap.getPixels(pixels, 0, ATLAS_WIDTH, 0, 0, ATLAS_WIDTH, ATLAS_HEIGHT);
        bitmap.recycle();
        return pixels;
    }

    private final class NativeSurface extends GLSurfaceView {
        private final NativeRenderer renderer;

        NativeSurface() {
            super(MainActivity.this);
            setEGLContextClientVersion(2);
            renderer = new NativeRenderer();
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
        private int width;
        private int height;

        @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            GlBridge.nativeSurfaceCreated(buildFontAtlas());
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
