package dev.ran.pong;

import android.app.Activity;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.util.Log;
import android.view.Choreographer;
import android.view.MotionEvent;
import android.view.PixelCopy;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;

/** One scene and input layer above two actual presentation backends. */
public final class MainActivity extends Activity {
    private static final String TAG = "RanPong";
    private static final int AUTO = 0, GL = 1, VK = 2;
    private static final int MENU = 0, GAME = 1, SETTINGS = 2;
    private static final int WHITE = 0xffffffff, BLUE = 0x64ffffff, PINK = 0xffb6c1ff;
    private static final int BACKGROUND = 0x111820, PANEL = 0x22323dff, MUTED = 0xb7c8d9ff;
    private static final int W = 320, H = 180, NO_TOUCH = -1;
    private static final int PROBE_X = 16, PROBE_Y = 154;
    private static final long STEP = 8_000_000L;
    static { System.loadLibrary("ran_pong"); }
    private static native void advance(int[] pose, int target, int ticks, boolean reset);
    private static native boolean glOpen(Surface s, String ball, String font);
    private static native boolean vkOpen(Surface s, String ball, String font, String vert, String frag);
    private static native void glClose();
    private static native void vkClose();
    private static native int glDraw(int[] list, int count, int bg);
    private static native int vkDraw(int[] list, int count, int bg);

    private final int[] pose = new int[6]; // paddle y, paddle y, ball x/y, score, score
    private final int[] commands = new int[256 * 10];
    private SurfaceView view;
    private Surface surface;
    private boolean resumed, scheduled, redrawLog, moved, vkLibrary, vkTried, fallback;
    private int scene = MENU, requested, surfacePreference, active, count, finger = NO_TOUCH, target = NO_TOUCH;
    private int rendererEpoch, probeAttempts;
    private boolean vkProbing, copyPending;
    private int fitX, fitY, fitW, fitH;
    private long time, probeDeadline;
    private String ball, font, vert, frag;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams params = getWindow().getAttributes();
            params.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_NEVER;
            getWindow().setAttributes(params);
        }
        try {
            ball = prepareAtlas("ball-atlas.png");
            font = prepareAtlas("ui-font.png");
            vert = copy("sprite.vert.spv");
            frag = copy("sprite.frag.spv");
        } catch (IOException ex) {
            Log.e(TAG, "assets", ex);
            showError("Не удалось загрузить файлы игры");
            return;
        }
        requested = getPreferences(MODE_PRIVATE).getInt("renderer", AUTO);
        surfacePreference = requested;
        installSurfaceView();
    }

    private void installSurfaceView() {
        SurfaceView installed = new SurfaceView(this);
        view = installed;
        installed.setContentDescription("Ran Pong — игровое поле");
        installed.getHolder().addCallback(new SurfaceHolder.Callback() {
            @Override public void surfaceCreated(SurfaceHolder holder) {
                if (view != installed) return;
                surface = holder.getSurface();
                if (resumed) switchRenderer(surfacePreference);
            }
            @Override public void surfaceChanged(SurfaceHolder holder, int format, int w, int h) {
                if (view != installed) return;
                fit(installed.getWidth(), installed.getHeight());
                redrawLog = true;
            }
            @Override public void surfaceDestroyed(SurfaceHolder holder) {
                if (view != installed) return;
                stopFrames();
                closeRenderer();
                surface = null;
            }
        });
        installed.setOnTouchListener((ignored, event) -> touch(event));
        setContentView(installed);
        fullScreen();
    }

    private void reopenSurface(int preference) {
        // Keep PixelCopy and the next graphics producer on different buffer queues.
        surfacePreference = preference;
        stopFrames();
        closeRenderer();
        surface = null;
        fitW = fitH = 0;
        installSurfaceView();
    }

    private void showError(String message) {
        TextView error = new TextView(this);
        error.setText(message);
        error.setGravity(android.view.Gravity.CENTER);
        setContentView(error);
    }

    // BitmapFactory is only a decoder here; every visible pixel is presented
    // by the chosen native renderer, not by Android Canvas.
    private String prepareAtlas(String name) throws IOException {
        Bitmap bitmap;
        try (InputStream in = getAssets().open(name)) {
            BitmapFactory.Options opts = new BitmapFactory.Options();
            opts.inScaled = false;
            bitmap = BitmapFactory.decodeStream(in, null, opts);
        }
        if (bitmap == null) throw new IOException(name);
        File out = new File(getCacheDir(), name + ".pam");
        try (FileOutputStream stream = new FileOutputStream(out)) {
            int w = bitmap.getWidth(), h = bitmap.getHeight();
            String header = "P7\nWIDTH " + w + "\nHEIGHT " + h + "\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n";
            stream.write(header.getBytes(StandardCharsets.US_ASCII));
            int[] row = new int[w];
            byte[] rgba = new byte[w * 4];
            for (int y = 0; y < h; ++y) {
                bitmap.getPixels(row, 0, w, 0, y, w, 1);
                for (int x = 0; x < w; ++x) {
                    int p = row[x];
                    rgba[x * 4] = (byte)(p >>> 16);
                    rgba[x * 4 + 1] = (byte)(p >>> 8);
                    rgba[x * 4 + 2] = (byte)p;
                    rgba[x * 4 + 3] = (byte)(p >>> 24);
                }
                stream.write(rgba);
            }
        } finally { bitmap.recycle(); }
        return out.getPath();
    }

    private String copy(String name) throws IOException {
        File out = new File(getCacheDir(), name);
        try (InputStream in = getAssets().open(name); FileOutputStream stream = new FileOutputStream(out)) {
            byte[] buffer = new byte[4096];
            for (int n; (n = in.read(buffer)) != -1; ) stream.write(buffer, 0, n);
        }
        return out.getPath();
    }

    @Override protected void onResume() {
        super.onResume();
        resumed = true;
        if (surface != null) switchRenderer(surfacePreference);
    }
    @Override protected void onPause() {
        resumed = false;
        stopFrames();
        closeRenderer();
        finger = target = NO_TOUCH;
        super.onPause();
    }
    @Override public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) fullScreen();
    }
    @SuppressWarnings("deprecation")
    private void fullScreen() {
        View decor = getWindow().getDecorView();
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController controller = decor.getWindowInsetsController();
            if (controller != null) {
                controller.hide(WindowInsets.Type.systemBars());
                controller.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                return;
            }
        }
        decor.setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
    }
    @Override public void onBackPressed() {
        if (scene != MENU) changeScene(MENU);
        else super.onBackPressed();
    }

    private boolean vulkanLibrary() {
        if (!vkTried) {
            vkTried = true;
            if (Build.VERSION.SDK_INT >= 24) {
                try {
                    System.loadLibrary("pong_vulkan");
                    vkLibrary = true;
                } catch (UnsatisfiedLinkError error) { Log.i(TAG, "Vulkan loader unavailable", error); }
            }
        }
        return vkLibrary;
    }
    private void closeRenderer() {
        ++rendererEpoch;
        vkProbing = copyPending = false;
        if (active == VK) vkClose();
        if (active == GL) glClose();
        active = AUTO;
    }
    private void switchRenderer(int preference) {
        if (!resumed || surface == null || !surface.isValid()) return;
        closeRenderer();
        fallback = false;
        if (preference != GL && vulkanLibrary() && vkOpen(surface, ball, font, vert, frag)) {
            active = VK;
            vkProbing = true;
            probeAttempts = 0;
            probeDeadline = SystemClock.uptimeMillis() + 1200;
        }
        if (active == AUTO && glOpen(surface, ball, font)) {
            active = GL;
            fallback = requested != GL;
        }
        if (active == AUTO) {
            Log.e(TAG, "no renderer could open a surface");
            showError("Нет доступного режима графики");
            return;
        }
        time = 0;
        redrawLog = true;
        schedule();
    }
    private void glFallback(String reason) {
        Log.w(TAG, reason + "; falling back to OpenGL ES");
        reopenSurface(GL);
    }

    // Some Android drivers accept the swapchain and present only the clear
    // color. Check a small visible primitive via PixelCopy before declaring
    // the renderer active. Do this only on activation, not on every frame.
    private void checkVulkanSurface() {
        if (!vkProbing || copyPending || fitW <= 0 || fitH <= 0) return;
        final int epoch = rendererEpoch;
        final int width = view.getWidth(), height = view.getHeight();
        if (width <= 0 || height <= 0) return;
        final Bitmap sample = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
        final int x = (fitX + PROBE_X * fitW / W) * W / width;
        final int y = (fitY + PROBE_Y * fitH / H) * H / height;
        copyPending = true;
        try {
            PixelCopy.request(surface, sample, result -> {
                int pixel = result == PixelCopy.SUCCESS ? sample.getPixel(x, y) : 0;
                sample.recycle();
                if (epoch != rendererEpoch) return;
                copyPending = false;
                boolean marked = ((pixel >>> 16) & 255) > 220 && ((pixel >>> 8) & 255) < 30 && (pixel & 255) > 220;
                if (marked) {
                    vkProbing = false;
                    redrawLog = true;
                } else if (++probeAttempts >= 4) {
                    glFallback("Vulkan did not display the startup test frame");
                }
            }, new Handler(Looper.getMainLooper()));
        } catch (IllegalArgumentException error) {
            sample.recycle();
            copyPending = false;
            if (++probeAttempts >= 4) glFallback("Vulkan surface could not be verified");
        }
    }

    private void setRenderer(int preference) {
        requested = preference;
        getPreferences(MODE_PRIVATE).edit().putInt("renderer", preference).apply();
        if (requested != active || requested == AUTO) reopenSurface(requested);
        else {
            surfacePreference = requested;
            fallback = false;
        }
        redrawLog = true;
    }
    private void schedule() {
        if (!scheduled && resumed && active != AUTO) {
            scheduled = true;
            Choreographer.getInstance().postFrameCallback(frame);
        }
    }
    private void stopFrames() {
        if (scheduled) Choreographer.getInstance().removeFrameCallback(frame);
        scheduled = false;
        time = 0;
    }
    private final Choreographer.FrameCallback frame = now -> {
        scheduled = false;
        if (!resumed || active == AUTO) return;
        if (vkProbing && SystemClock.uptimeMillis() >= probeDeadline) {
            glFallback("Vulkan startup frame verification timed out");
            return;
        }
        if (scene == GAME && !won()) {
            if (time == 0 || now < time) time = now;
            if (now - time > 6 * STEP) time = now - 6 * STEP;
            int ticks = (int)((now - time) / STEP);
            if (ticks > 0) {
                int before = pose[0];
                advance(pose, target, ticks, false);
                time += ticks * STEP;
                if (!moved && pose[0] != before && target != NO_TOUCH) {
                    moved = true;
                    Log.i(TAG, "paddle moved");
                }
            }
        }
        drawScene();
        if (vkProbing) rect(PROBE_X - 6, PROBE_Y - 6, 12, 12, 0xff00ffff);
        int result = active == VK ? vkDraw(commands, count, BACKGROUND) : glDraw(commands, count, BACKGROUND);
        if (result < 0) {
            if (active == VK) {
                glFallback("Vulkan presentation failed");
            } else {
                closeRenderer();
                showError("Не удалось отобразить игру");
            }
        } else if (result > 0 && vkProbing) {
            checkVulkanSurface();
        } else if (result > 0 && redrawLog && fitW > 0 && fitH > 0) {
            redrawLog = false;
            int[] pos = new int[2];
            view.getLocationOnScreen(pos);
            Log.i(TAG, "frame scene=" + scene + " renderer=" + (active == VK ? "Vulkan" : "OpenGL") +
                  " fallback=" + fallback + " viewport=" + (fitX + pos[0]) + "," + (fitY + pos[1]) + "," + fitW + "," + fitH);
        }
        schedule();
    };

    private void fit(int w, int h) {
        fitW = w; fitH = h;
        if ((long)w * H > (long)h * W) fitW = h * W / H;
        else fitH = w * H / W;
        fitX = (w - fitW) / 2;
        fitY = (h - fitH) / 2;
    }
    private void changeScene(int next) {
        scene = next;
        finger = target = NO_TOUCH;
        redrawLog = true;
    }
    private boolean won() { return pose[4] == 9 || pose[5] == 9; }
    private void startGame() {
        advance(pose, NO_TOUCH, 0, true);
        time = 0;
        moved = false;
        changeScene(GAME);
    }
    private static boolean hit(int x, int y, int l, int t, int w, int h) {
        return x >= l && y >= t && x < l + w && y < t + h;
    }
    private boolean touch(MotionEvent event) {
        if (fitW <= 0 || fitH <= 0) return true;
        int action = event.getActionMasked(), i = event.getActionIndex();
        if (action == MotionEvent.ACTION_CANCEL) { target = finger = NO_TOUCH; return true; }
        if (action == MotionEvent.ACTION_MOVE && finger != NO_TOUCH) {
            int index = event.findPointerIndex(finger);
            if (index >= 0) target = Math.max(0, Math.min(H - 1, (int)Math.floor((event.getY(index) - fitY) * H / fitH)));
            return true;
        }
        if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_POINTER_UP) {
            if (event.getPointerId(i) == finger) target = finger = NO_TOUCH;
            return true;
        }
        if (action != MotionEvent.ACTION_DOWN) return true;
        if (!hit((int)Math.floor(event.getX(i)), (int)Math.floor(event.getY(i)), fitX, fitY, fitW, fitH)) return true;
        int x = (int)((event.getX(i) - fitX) * W / fitW), y = (int)((event.getY(i) - fitY) * H / fitH);
        if (scene == MENU) {
            if (hit(x,y,276,10,34,30)) changeScene(SETTINGS);
            else if (hit(x,y,105,101,110,27)) startGame();
        } else if (scene == SETTINGS) {
            if (hit(x,y,10,10,32,25)) changeScene(MENU);
            else if (hit(x,y,56,92,64,24)) setRenderer(AUTO);
            else if (hit(x,y,128,92,64,24)) setRenderer(VK);
            else if (hit(x,y,200,92,64,24)) setRenderer(GL);
        } else {
            if (hit(x,y,10,8,32,23)) changeScene(MENU);
            else if (won()) {
                if (hit(x,y,105,110,110,25)) startGame();
            } else if (x < W / 2) {
                target = y;
                finger = event.getPointerId(i);
            }
        }
        return true;
    }

    private void item(int texture, int x, int y, int w, int h, int sx, int sy, int sw, int sh, int rgba) {
        int p = count++ * 10;
        commands[p] = texture; commands[p+1] = x; commands[p+2] = y; commands[p+3] = w; commands[p+4] = h;
        commands[p+5] = sx; commands[p+6] = sy; commands[p+7] = sw; commands[p+8] = sh; commands[p+9] = rgba;
    }
    private void rect(int x, int y, int w, int h, int tint) { item(0,x,y,w,h,0,0,0,0,tint); }
    private void label(String value, int x, int y, int scale, int color) {
        for (int i = 0; i < value.length(); ++i) {
            char c = value.charAt(i);
            int slot = c >= ' ' && c <= '~' ? c - ' ' : c >= 'А' && c <= 'я' ? c - 'А' + 95 : c == 'Ё' ? 159 : c == 'ё' ? 160 : 31;
            if (slot != 0) item(2,x,y,6*scale,8*scale,(slot % 16)*6,(slot / 16)*8,6,8,color);
            x += 6 * scale;
        }
    }
    private void center(String text, int y, int scale, int color) { label(text, (W - text.length() * 6 * scale) / 2, y, scale, color); }
    private void button(String label, int x, int y, int w, int h, boolean selected) {
        rect(x,y,w,h,selected ? 0x245765ff : PANEL);
        label(label, x + (w - label.length()*6) / 2, y + (h-8)/2, 1, selected ? BLUE : WHITE);
    }
    private void back(int y) {
        rect(10,y,32,23,PANEL);
        rect(20,y+10,12,2,WHITE);
        for (int i = 0; i < 5; ++i) {
            rect(19+i,y+10-i,2,2,WHITE);
            rect(19+i,y+10+i,2,2,WHITE);
        }
    }
    private void gear() {
        rect(276,10,34,30,PANEL);
        rect(285,18,16,14,MUTED);
        rect(290,15,6,20,MUTED);
        rect(282,22,22,6,MUTED);
        rect(284,17,4,4,MUTED); rect(298,17,4,4,MUTED);
        rect(284,29,4,4,MUTED); rect(298,29,4,4,MUTED);
        rect(290,22,6,6,PANEL);
    }
    private void arena(boolean live) {
        for (int y = 8; y < H - 4; y += 12) rect(159,y,2,5,0x314659ff);
        rect(10,live ? pose[0] : 74,4,32,BLUE);
        rect(306,live ? pose[1] : 74,4,32,PINK);
        int cell = (int)((SystemClock.uptimeMillis()/120) % 4);
        item(1,live ? pose[2] : 158,live ? pose[3] : 88,4,4,(cell%2)*16,(cell/2)*16,16,16,WHITE);
    }
    private void drawScene() {
        count = 0;
        if (scene == MENU) {
            arena(false);
            rect(77,44,166,100,BACKGROUND << 8 | 255);
            center("RAN PONG", 57, 3, BLUE);
            center("ИГРА ДО 9 ОЧКОВ", 87, 1, MUTED);
            button("ИГРАТЬ",105,101,110,27,true);
            center("ВЕДИ РАКЕТКУ ПАЛЬЦЕМ", 150, 1, MUTED);
            gear();
        } else if (scene == SETTINGS) {
            back(10);
            center("ГРАФИКА", 39, 2, WHITE);
            center("АКТИВНО: " + (active == VK ? "VULKAN" : "OPENGL ES"), 67, 1, BLUE);
            button("АВТО",56,92,64,24,requested == AUTO);
            button("VULKAN",128,92,64,24,requested == VK);
            button("OPENGL ES",200,92,64,24,requested == GL);
            if (fallback) center("VULKAN НЕДОСТУПЕН", 132, 1, PINK);
        } else {
            arena(true);
            back(8);
            label(Integer.toString(pose[4]),142,8,2,BLUE);
            label("-",154,8,2,WHITE);
            label(Integer.toString(pose[5]),166,8,2,PINK);
            if (won()) {
                rect(72,65,176,76,PANEL);
                center(pose[4] == 9 ? "ТЫ ПОБЕДИЛ" : "БОТ ПОБЕДИЛ", 80, 2, pose[4] == 9 ? BLUE : PINK);
                button("ЗАНОВО",105,110,110,25,true);
            }
        }
    }
}
