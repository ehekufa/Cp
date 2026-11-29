package dev.ran.playground;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Toast;
import java.util.regex.Pattern;

/** Offline HTML canvas editor for pixel art and Ran source generation. */
public final class PixelStudioActivity extends Activity {
    private static final int PICK_IMAGE_REQUEST = 4041;
    private static final int SAVE_CODE_REQUEST = 4042;
    private static final Pattern GENERATED_PIXEL_PROGRAM = Pattern.compile(
            "fn\\s+draw_pixel_art\\s*\\(\\s*\\)\\s*\\{\\s*(?:pixel_rect\\s*\\(\\s*\\d+\\s*,\\s*\\d+\\s*,\\s*\\d+\\s*,\\s*\\d+\\s*,\\s*0x[0-9a-fA-F]{1,6}\\s*\\)\\s*;\\s*)*\\}\\s*fn\\s+main\\s*\\(\\s*\\)\\s*\\{\\s*draw_pixel_art\\s*\\(\\s*\\)\\s*;\\s*\\}\\s*");
    private WebView webView;
    private ValueCallback<Uri[]> pendingFileCallback;
    private String pendingCodeToSave;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        int nightMode = getResources().getConfiguration().uiMode & android.content.res.Configuration.UI_MODE_NIGHT_MASK;
        boolean dark = nightMode == android.content.res.Configuration.UI_MODE_NIGHT_YES;
        getWindow().setStatusBarColor(dark ? 0xff17121d : 0xfff6f1f8);
        getWindow().setNavigationBarColor(dark ? 0xff17121d : 0xfff6f1f8);
        getWindow().getDecorView().setSystemUiVisibility(dark ? 0 : android.view.View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR);
        webView = new WebView(this);
        webView.setBackgroundColor(dark ? 0xff17121d : 0xfff6f1f8);
        WebSettings settings = webView.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(false);
        settings.setAllowFileAccess(true);
        settings.setAllowContentAccess(true);
        settings.setAllowFileAccessFromFileURLs(false);
        settings.setAllowUniversalAccessFromFileURLs(false);
        webView.addJavascriptInterface(new StudioBridge(), "PixelStudioBridge");
        webView.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView view, String url) {
                return url == null || !url.startsWith("file:///android_asset/");
            }
            @Override public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                return shouldOverrideUrlLoading(view, request.getUrl().toString());
            }
        });
        webView.setWebChromeClient(new WebChromeClient() {
            @Override public boolean onShowFileChooser(WebView view, ValueCallback<Uri[]> callback, FileChooserParams params) {
                if (pendingFileCallback != null) pendingFileCallback.onReceiveValue(null);
                pendingFileCallback = callback;
                Intent pick = new Intent(Intent.ACTION_GET_CONTENT);
                pick.addCategory(Intent.CATEGORY_OPENABLE);
                pick.setType("image/*");
                try {
                    startActivityForResult(Intent.createChooser(pick, "Выбрать картинку"), PICK_IMAGE_REQUEST);
                } catch (RuntimeException error) {
                    pendingFileCallback = null;
                    callback.onReceiveValue(null);
                    Toast.makeText(PixelStudioActivity.this, "Не удалось открыть выбор изображения", Toast.LENGTH_SHORT).show();
                }
                return true;
            }
        });
        setContentView(webView);
        webView.loadUrl("file:///android_asset/pixel_studio.html");
    }

    @Override protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == SAVE_CODE_REQUEST) {
            String code = pendingCodeToSave;
            pendingCodeToSave = null;
            if (resultCode == RESULT_OK && data != null && data.getData() != null && code != null) {
                try (java.io.OutputStream output = getContentResolver().openOutputStream(data.getData())) {
                    if (output == null) throw new java.io.IOException("Не удалось открыть файл");
                    output.write(code.getBytes(java.nio.charset.StandardCharsets.UTF_8));
                    Toast.makeText(this, "Файл pixel_art.rn сохранён", Toast.LENGTH_SHORT).show();
                } catch (Exception error) {
                    Toast.makeText(this, "Не удалось сохранить Ran файл: " + error.getMessage(), Toast.LENGTH_LONG).show();
                }
            }
            return;
        }
        if (requestCode != PICK_IMAGE_REQUEST || pendingFileCallback == null) return;
        Uri[] result = null;
        if (resultCode == RESULT_OK && data != null) {
            Uri uri = data.getData();
            if (uri != null) result = new Uri[] { uri };
        }
        pendingFileCallback.onReceiveValue(result);
        pendingFileCallback = null;
    }

    @Override protected void onDestroy() {
        if (pendingFileCallback != null) pendingFileCallback.onReceiveValue(null);
        pendingFileCallback = null;
        if (webView != null) { webView.removeJavascriptInterface("PixelStudioBridge"); webView.destroy(); }
        super.onDestroy();
    }

    private final class StudioBridge {
        @android.webkit.JavascriptInterface public void copyCode(String code) {
            if (code == null || code.length() > 1_000_000) return;
            runOnUiThread(() -> {
                ClipboardManager clipboard = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
                clipboard.setPrimaryClip(ClipData.newPlainText("Ran Pixel Art", code));
                Toast.makeText(PixelStudioActivity.this, "Код Ran скопирован", Toast.LENGTH_SHORT).show();
            });
        }

        @android.webkit.JavascriptInterface public void saveCode(String code) {
            if (code == null || code.length() > 1_000_000) return;
            runOnUiThread(() -> {
                pendingCodeToSave = code;
                Intent save = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                save.addCategory(Intent.CATEGORY_OPENABLE);
                save.setType("text/plain");
                save.putExtra(Intent.EXTRA_TITLE, "pixel_art.rn");
                try { startActivityForResult(save, SAVE_CODE_REQUEST); }
                catch (RuntimeException error) { pendingCodeToSave = null; Toast.makeText(PixelStudioActivity.this, "Не удалось открыть сохранение файла", Toast.LENGTH_SHORT).show(); }
            });
        }

        @android.webkit.JavascriptInterface public String checkCode(String code) {
            if (code == null || code.length() > 1_000_000) return "ERROR: Размер кода превышает 1 МиБ.";
            String normalized = code.replaceAll("(?m)//[^\\r\\n]*", "").trim();
            if (!GENERATED_PIXEL_PROGRAM.matcher(normalized).matches()) return "ERROR: Проверка запускает только безопасный шаблон Pixel Studio (pixel_rect + main).";
            CguiBridge.ProgramResult result = CguiBridge.runProgram(normalized, null);
            if (result.text.startsWith("Ошибка:") || result.text.startsWith("Ошибка загрузки")) return "ERROR: " + result.text;
            return "OK: компилятор и IR runtime приняли программу; отрисовано блоков: " + result.pixelRects.size();
        }
    }
}
