package dev.cplus.playground;

import android.app.Activity;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Java-only Android playground. Preview work runs away from the UI thread. */
public class MainActivity extends Activity {
    private static final int BG = 0xff0c111b;
    private static final int PANEL = 0xff141d2b;
    private static final int PANEL_SOFT = 0xff192435;
    private static final int TEXT = 0xffeff4fb;
    private static final int MUTED = 0xff8d9bb0;
    private static final int MINT = 0xff8cf2bd;
    private static final int GOLD = 0xffffd477;
    private static final String SAMPLE = "fn main() {\n    print(\"С Новым годом, C+!\");\n    print(2026);\n}";
    private static final Pattern PRINT = Pattern.compile(
            "print\\s*\\(\\s*(?:\\\"((?:\\\\.|[^\\\"\\\\])*)\\\"|(-?\\d+))\\s*\\)\\s*;");

    private final ExecutorService previewWorker = Executors.newSingleThreadExecutor(r -> {
        Thread thread = new Thread(r, "cplus-preview-worker");
        thread.setDaemon(true);
        return thread;
    });
    private final Handler mainThread = new Handler(Looper.getMainLooper());
    private EditText editor;
    private Button runButton;
    private Button resetButton;
    private TextView status;
    private TextView output;
    private volatile boolean closing;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().setStatusBarColor(BG);
        getWindow().setNavigationBarColor(BG);

        LinearLayout page = new LinearLayout(this);
        page.setOrientation(LinearLayout.VERTICAL);
        page.setPadding(dp(22), dp(20), dp(22), dp(24));
        page.setBackgroundColor(BG);

        LinearLayout brand = row();
        TextView mark = label("NY", 16, BG, true);
        mark.setGravity(Gravity.CENTER);
        mark.setBackground(rounded(MINT, dp(15), MINT, 0));
        brand.addView(mark, new LinearLayout.LayoutParams(dp(48), dp(48)));
        LinearLayout brandText = column();
        brandText.setPadding(dp(12), 0, 0, 0);
        brandText.addView(label("CpH26NY", 15, TEXT, true));
        brandText.addView(label("cgui " + CguiBridge.nativeVersion() + "  ·  NEW YEAR", 10, MINT, true));
        brand.addView(brandText, new LinearLayout.LayoutParams(0, -2, 1));
        TextView badge = label("✦  2026", 10, GOLD, true);
        badge.setGravity(Gravity.CENTER);
        badge.setPadding(dp(10), dp(8), dp(10), dp(8));
        badge.setBackground(rounded(PANEL, dp(20), 0xff263448, dp(1)));
        brand.addView(badge);
        page.addView(brand);

        LinearLayout holidayBanner = row();
        holidayBanner.setGravity(Gravity.CENTER_VERTICAL);
        holidayBanner.setPadding(dp(16), dp(9), dp(8), dp(9));
        holidayBanner.setBackground(rounded(0xff13251f, dp(20), 0xff31553f, dp(1)));
        LinearLayout greeting = column();
        greeting.addView(label("ПРАЗДНИЧНАЯ СБОРКА", 10, GOLD, true));
        TextView greetingTitle = label("С Новым\nгодом!", 25, TEXT, true);
        LinearLayout.LayoutParams greetingTitleParams = params(-1, -2);
        greetingTitleParams.topMargin = dp(5);
        greeting.addView(greetingTitle, greetingTitleParams);
        TextView greetingNote = label("Вдохновляйся.\nСоздавай на C+.", 12, MUTED, false);
        LinearLayout.LayoutParams greetingNoteParams = params(-1, -2);
        greetingNoteParams.topMargin = dp(4);
        greeting.addView(greetingNote, greetingNoteParams);
        holidayBanner.addView(greeting, new LinearLayout.LayoutParams(0, -2, 1));
        holidayBanner.addView(new ChristmasTreeView(), new LinearLayout.LayoutParams(dp(112), dp(138)));
        LinearLayout.LayoutParams holidayParams = params(-1, -2);
        holidayParams.topMargin = dp(18);
        page.addView(holidayBanner, holidayParams);

        TextView eyebrow = label("НОВЫЙ ГОД  ·  НОВЫЕ ИДЕИ", 11, MINT, true);
        LinearLayout.LayoutParams eyebrowParams = params(-1, -2);
        eyebrowParams.topMargin = dp(20);
        page.addView(eyebrow, eyebrowParams);
        TextView headline = label("Код зажигает\nновые идеи.", 29, TEXT, true);
        LinearLayout.LayoutParams headlineParams = params(-1, -2);
        headlineParams.topMargin = dp(7);
        page.addView(headline, headlineParams);
        TextView description = label("Праздничный C+ Playground — экспериментируй\nс кодом и собирай свои идеи в 2026 году.", 14, MUTED, false);
        LinearLayout.LayoutParams descriptionParams = params(-1, -2);
        descriptionParams.topMargin = dp(8);
        descriptionParams.bottomMargin = dp(19);
        page.addView(description, descriptionParams);

        LinearLayout actions = row();
        runButton = new Button(this);
        runButton.setText("▶   Запустить код");
        runButton.setAllCaps(false);
        runButton.setTextColor(BG);
        runButton.setTextSize(14);
        runButton.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        runButton.setBackground(rounded(MINT, dp(14), MINT, 0));
        actions.addView(runButton, new LinearLayout.LayoutParams(0, dp(52), 1));
        resetButton = new Button(this);
        resetButton.setText("Сбросить");
        resetButton.setAllCaps(false);
        resetButton.setTextColor(TEXT);
        resetButton.setTextSize(14);
        resetButton.setBackground(rounded(PANEL_SOFT, dp(14), 0xff29384d, dp(1)));
        LinearLayout.LayoutParams resetParams = new LinearLayout.LayoutParams(0, dp(52), 1);
        resetParams.leftMargin = dp(10);
        actions.addView(resetButton, resetParams);
        page.addView(actions);

        LinearLayout editorCard = column();
        editorCard.setBackground(rounded(PANEL, dp(18), 0xff243247, dp(1)));
        LinearLayout editorToolbar = row();
        editorToolbar.setGravity(Gravity.CENTER_VERTICAL);
        editorToolbar.setPadding(dp(15), 0, dp(15), 0);
        TextView fileName = label("●   main.cp", 12, 0xffd8e1ee, true);
        editorToolbar.addView(fileName, new LinearLayout.LayoutParams(0, dp(46), 1));
        TextView languageTag = label("C+", 11, MINT, true);
        languageTag.setGravity(Gravity.CENTER);
        languageTag.setPadding(dp(10), dp(5), dp(10), dp(5));
        languageTag.setBackground(rounded(0xff203a35, dp(20), 0xff2c5b4a, dp(1)));
        editorToolbar.addView(languageTag);
        editorCard.addView(editorToolbar);

        editor = new EditText(this);
        editor.setText(SAMPLE);
        editor.setTextColor(0xffe5ecff);
        editor.setHintTextColor(0xff77839a);
        editor.setTextSize(14);
        editor.setTypeface(Typeface.MONOSPACE);
        editor.setGravity(Gravity.TOP | Gravity.START);
        editor.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_MULTI_LINE
                | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
        editor.setPadding(dp(16), dp(12), dp(16), dp(14));
        editor.setBackgroundColor(0x00000000);
        editor.setMinLines(7);
        editor.setVerticalScrollBarEnabled(true);
        editorCard.addView(editor, params(-1, dp(218)));
        LinearLayout.LayoutParams editorCardParams = params(-1, -2);
        editorCardParams.topMargin = dp(16);
        page.addView(editorCard, editorCardParams);

        LinearLayout outputHeader = row();
        outputHeader.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams outputHeaderParams = params(-1, dp(43));
        outputHeaderParams.topMargin = dp(16);
        page.addView(outputHeader, outputHeaderParams);
        outputHeader.addView(label("РЕЗУЛЬТАТ", 11, 0xffa6b4c7, true), new LinearLayout.LayoutParams(0, -2, 1));
        status = label("ГОТОВ", 10, MINT, true);
        status.setPadding(dp(10), dp(6), dp(10), dp(6));
        status.setBackground(rounded(0xff173328, dp(18), 0xff27513e, dp(1)));
        outputHeader.addView(status);

        output = label("Нажми «Запустить код», чтобы увидеть результат.", 13, MINT, false);
        output.setTypeface(Typeface.MONOSPACE);
        output.setGravity(Gravity.TOP | Gravity.START);
        output.setPadding(dp(15), dp(14), dp(15), dp(14));
        output.setBackground(rounded(PANEL, dp(16), 0xff243247, dp(1)));
        page.addView(output, params(-1, dp(92)));

        TextView footer = label("CpH26NY   ·   C+ New Year Edition   ·   2026", 11, MUTED, false);
        footer.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams footerParams = params(-1, -2);
        footerParams.topMargin = dp(18);
        page.addView(footer, footerParams);

        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setClipToPadding(false);
        scroll.addView(page);
        setContentView(scroll);

        runButton.setOnClickListener(v -> runPreviewInBackground());
        resetButton.setOnClickListener(v -> {
            editor.setText(SAMPLE);
            output.setText("Пример восстановлен. Нажми запуск.");
            setStatus("ГОТОВ", MINT);
        });
    }

    private void runPreviewInBackground() {
        final String source = editor.getText().toString();
        runButton.setEnabled(false);
        resetButton.setEnabled(false);
        editor.setEnabled(false);
        setStatus("РАБОТАЕТ", 0xffffd479);
        output.setText("Выполняется в фоновом потоке…");
        previewWorker.execute(() -> {
            final String result = runPreview(source);
            mainThread.post(() -> {
                if (closing) return;
                output.setText(result);
                setStatus(result.startsWith("Ошибка:") ? "ОШИБКА" : "ГОТОВО", result.startsWith("Ошибка:") ? 0xffff8c8c : MINT);
                runButton.setEnabled(true);
                resetButton.setEnabled(true);
                editor.setEnabled(true);
            });
        });
    }

    /** Small UI demonstration; the Rust compiler handles the actual implemented language subset. */
    private String runPreview(String source) {
        Matcher matcher = PRINT.matcher(source);
        StringBuilder result = new StringBuilder();
        int matches = 0;
        while (matcher.find()) {
            matches++;
            if (matcher.group(1) != null) {
                result.append(matcher.group(1).replace("\\n", "\n")
                        .replace("\\t", "\t").replace("\\\"", "\""));
            } else {
                result.append(matcher.group(2));
            }
            result.append('\n');
        }
        if (matches == 0) return "Нет поддерживаемых print-инструкций.\nПоддерживаются строки и целые числа.";
        return result.toString().trim();
    }

    @Override protected void onDestroy() {
        closing = true;
        previewWorker.shutdownNow();
        super.onDestroy();
    }

    private LinearLayout row() {
        LinearLayout view = new LinearLayout(this);
        view.setOrientation(LinearLayout.HORIZONTAL);
        return view;
    }
    private LinearLayout column() {
        LinearLayout view = new LinearLayout(this);
        view.setOrientation(LinearLayout.VERTICAL);
        return view;
    }
    private TextView label(String text, int size, int color, boolean bold) {
        TextView view = new TextView(this);
        view.setText(text);
        view.setTextColor(color);
        view.setTextSize(size);
        if (bold) view.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        return view;
    }
    private GradientDrawable rounded(int color, int radius, int stroke, int strokeWidth) {
        GradientDrawable shape = new GradientDrawable();
        shape.setColor(color);
        shape.setCornerRadius(radius);
        if (strokeWidth > 0) shape.setStroke(strokeWidth, stroke);
        return shape;
    }
    private LinearLayout.LayoutParams params(int width, int height) {
        return new LinearLayout.LayoutParams(width, height);
    }
    private void setStatus(String text, int color) {
        status.setText(text);
        status.setTextColor(color);
    }
    private int dp(int value) {
        return (int) (value * getResources().getDisplayMetrics().density + 0.5f);
    }

    /** A fully native, asset-free holiday tree illustration. */
    private final class ChristmasTreeView extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final int[] bulbColors = {0xffff7181, GOLD, 0xff8bd8ff, 0xffff7181, GOLD, 0xff8bd8ff, GOLD, 0xffff7181};

        ChristmasTreeView() {
            super(MainActivity.this);
            setContentDescription("Новогодняя ёлка с гирляндой");
        }

        @Override protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            canvas.save();
            canvas.scale(getWidth() / 120f, getHeight() / 150f);

            paint.setStyle(Paint.Style.FILL);
            paint.setColor(0x223df2a0);
            canvas.drawCircle(60, 78, 49, paint);

            paint.setColor(0xff81532f);
            canvas.drawRoundRect(54, 112, 66, 139, 3, 3, paint);
            triangle(canvas, 60, 20, 42, 62, 78, 0xff2c8d61);
            triangle(canvas, 60, 42, 31, 91, 89, 0xff20784f);
            triangle(canvas, 60, 64, 19, 123, 101, 0xff176541);

            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(2.2f);
            paint.setStrokeCap(Paint.Cap.ROUND);
            paint.setColor(0xffffd477);
            Path garland = new Path();
            garland.moveTo(47, 58);
            garland.quadTo(62, 69, 75, 62);
            garland.moveTo(37, 83);
            garland.quadTo(60, 96, 84, 83);
            garland.moveTo(27, 108);
            garland.quadTo(60, 119, 93, 108);
            canvas.drawPath(garland, paint);

            paint.setStyle(Paint.Style.FILL);
            float[][] bulbs = {{45, 61}, {58, 68}, {73, 64}, {37, 84}, {53, 91}, {72, 91}, {84, 84}, {29, 108}, {47, 114}, {68, 114}, {89, 108}};
            for (int i = 0; i < bulbs.length; i++) {
                paint.setColor(bulbColors[i % bulbColors.length]);
                canvas.drawCircle(bulbs[i][0], bulbs[i][1], 3.1f, paint);
            }

            paint.setColor(GOLD);
            Path star = new Path();
            for (int i = 0; i < 10; i++) {
                double angle = -Math.PI / 2 + i * Math.PI / 5;
                float radius = i % 2 == 0 ? 9 : 4;
                float x = 60 + (float) Math.cos(angle) * radius;
                float y = 17 + (float) Math.sin(angle) * radius;
                if (i == 0) star.moveTo(x, y); else star.lineTo(x, y);
            }
            star.close();
            canvas.drawPath(star, paint);

            paint.setColor(0xfff4fbff);
            canvas.drawCircle(17, 43, 1.8f, paint);
            canvas.drawCircle(97, 48, 1.5f, paint);
            canvas.drawCircle(16, 91, 1.3f, paint);
            canvas.drawCircle(105, 78, 1.8f, paint);
            canvas.drawCircle(103, 28, 1.2f, paint);
            canvas.restore();
        }

        private void triangle(Canvas canvas, float topX, float topY, float leftX, float baseY,
                              float rightX, int color) {
            paint.setColor(color);
            paint.setStyle(Paint.Style.FILL);
            Path shape = new Path();
            shape.moveTo(topX, topY);
            shape.lineTo(leftX, baseY);
            shape.quadTo(60, baseY + 5, rightX, baseY);
            shape.close();
            canvas.drawPath(shape, paint);
        }
    }
}
