package dev.cplus.playground;

import android.app.Activity;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** Thin Android host: menu metadata and selected programs come from C+ files. */
public class MainActivity extends Activity {
    private static final int BG = 0xff0c111b;
    private static final int PANEL = 0xff141d2b;
    private static final int PANEL_SOFT = 0xff192435;
    private static final int TEXT = 0xffeff4fb;
    private static final int MUTED = 0xff8d9bb0;
    private static final int MINT = 0xff8cf2bd;
    private static final int GOLD = 0xffffd477;
    private static final int MAX_SOURCE_BYTES = 16 * 1024 * 1024;

    private final ExecutorService compilerWorker = Executors.newSingleThreadExecutor(r -> {
        Thread thread = new Thread(r, "cplus-project-worker");
        thread.setDaemon(true);
        return thread;
    });
    private final Handler mainThread = new Handler(Looper.getMainLooper());
    private LinearLayout gameList;
    private TextView output;
    private TextView status;
    private volatile boolean closing;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().setStatusBarColor(BG);
        getWindow().setNavigationBarColor(BG);

        LinearLayout page = column();
        page.setPadding(dp(22), dp(24), dp(22), dp(26));
        page.setBackgroundColor(BG);

        LinearLayout brand = row();
        TextView mark = label("C+", 18, BG, true);
        mark.setGravity(Gravity.CENTER);
        mark.setBackground(rounded(MINT, 16, MINT, 0));
        brand.addView(mark, new LinearLayout.LayoutParams(dp(52), dp(52)));
        LinearLayout brandName = column();
        brandName.setPadding(dp(13), dp(5), 0, 0);
        brandName.addView(label("CpH26NY", 17, TEXT, true));
        brandName.addView(label("PROJECT · " + CguiBridge.nativeVersion(), 10, MINT, true));
        brand.addView(brandName, new LinearLayout.LayoutParams(0, -2, 1));
        TextView year = label("✦  2026", 12, GOLD, true);
        year.setGravity(Gravity.CENTER);
        year.setPadding(dp(12), dp(9), dp(12), dp(9));
        year.setBackground(rounded(PANEL, 20, 0xff29384d, dp(1)));
        brand.addView(year);
        page.addView(brand);

        TextView hero = label("Что запустить?", 29, TEXT, true);
        LinearLayout.LayoutParams heroParams = params(-1, -2);
        heroParams.topMargin = dp(26);
        page.addView(hero, heroParams);
        TextView note = label("Корневой main.cp объявляет меню на C+.\nВыбери программу — она запустится из test/.", 14, MUTED, false);
        LinearLayout.LayoutParams noteParams = params(-1, -2);
        noteParams.topMargin = dp(8);
        page.addView(note, noteParams);

        TextView menuHeading = label("ПРОГРАММЫ ИЗ main.cp", 11, GOLD, true);
        LinearLayout.LayoutParams menuHeadingParams = params(-1, -2);
        menuHeadingParams.topMargin = dp(25);
        menuHeadingParams.bottomMargin = dp(10);
        page.addView(menuHeading, menuHeadingParams);
        gameList = column();
        page.addView(gameList, params(-1, -2));

        LinearLayout outputHeader = row();
        outputHeader.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams outputHeaderParams = params(-1, dp(44));
        outputHeaderParams.topMargin = dp(14);
        page.addView(outputHeader, outputHeaderParams);
        outputHeader.addView(label("ВЫВОД C+", 11, 0xffa6b4c7, true), new LinearLayout.LayoutParams(0, -2, 1));
        status = label("ГОТОВ", 10, MINT, true);
        status.setPadding(dp(10), dp(6), dp(10), dp(6));
        status.setBackground(rounded(0xff173328, 18, 0xff27513e, dp(1)));
        outputHeader.addView(status);

        output = label("Выбери пункт выше. Каждая карточка запускает свой .cp файл через общий C+ frontend.", 13, MINT, false);
        output.setTypeface(Typeface.MONOSPACE);
        output.setGravity(Gravity.TOP | Gravity.START);
        output.setPadding(dp(15), dp(14), dp(15), dp(14));
        output.setBackground(rounded(PANEL, 16, 0xff243247, dp(1)));
        page.addView(output, params(-1, dp(160)));

        TextView footer = label("main.cp → game(...) → test/*.cp → fn main()", 10, MUTED, false);
        footer.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams footerParams = params(-1, -2);
        footerParams.topMargin = dp(18);
        page.addView(footer, footerParams);

        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setClipToPadding(false);
        scroll.addView(page);
        setContentView(scroll);
        loadProjectMenu();
    }

    private void loadProjectMenu() {
        try {
            String mainSource = readAsset("main.cp");
            List<CguiBridge.GameEntry> entries = CguiBridge.listGames(mainSource);
            if (entries.isEmpty()) {
                output.setText("В main.cp пока нет пунктов game(название, путь). Добавь их, например, для test/snake.cp.");
                setStatus("ПУСТО", GOLD);
                return;
            }
            for (CguiBridge.GameEntry entry : entries) addGameButton(entry);
        } catch (Exception error) {
            output.setText("Ошибка чтения проекта main.cp: " + error.getMessage());
            setStatus("ОШИБКА", 0xffff8c8c);
        }
    }

    private void addGameButton(CguiBridge.GameEntry entry) {
        LinearLayout card = row();
        card.setGravity(Gravity.CENTER_VERTICAL);
        card.setPadding(dp(15), dp(12), dp(12), dp(12));
        card.setBackground(rounded(PANEL, 16, 0xff29384d, dp(1)));
        LinearLayout details = column();
        details.addView(label(entry.title, 16, TEXT, true));
        TextView path = label(entry.sourcePath, 11, MUTED, false);
        LinearLayout.LayoutParams pathParams = params(-1, -2);
        pathParams.topMargin = dp(3);
        details.addView(path, pathParams);
        card.addView(details, new LinearLayout.LayoutParams(0, -2, 1));
        TextView play = label("▶", 18, MINT, true);
        play.setGravity(Gravity.CENTER);
        card.addView(play, new LinearLayout.LayoutParams(dp(42), dp(42)));
        LinearLayout.LayoutParams cardParams = params(-1, -2);
        cardParams.bottomMargin = dp(9);
        gameList.addView(card, cardParams);
        card.setContentDescription("Запустить " + entry.title);
        card.setOnClickListener(view -> runGame(entry));
    }

    private void runGame(CguiBridge.GameEntry entry) {
        setStatus("ЗАПУСК", GOLD);
        output.setText("Компиляция " + entry.sourcePath + " через C+ frontend…");
        setGameButtonsEnabled(false);
        compilerWorker.execute(() -> {
            final String result;
            try {
                result = CguiBridge.runSource(readAsset(entry.sourcePath));
            } catch (Exception error) {
                mainThread.post(() -> finishRun("Ошибка чтения " + entry.sourcePath + ": " + error.getMessage()));
                return;
            }
            mainThread.post(() -> finishRun(result));
        });
    }

    private void finishRun(String result) {
        if (closing) return;
        output.setText(result.isEmpty() ? "Программа завершилась без вывода." : result);
        boolean failed = result.startsWith("Ошибка:");
        setStatus(failed ? "ОШИБКА" : "ГОТОВО", failed ? 0xffff8c8c : MINT);
        setGameButtonsEnabled(true);
    }

    private void setGameButtonsEnabled(boolean enabled) {
        for (int i = 0; i < gameList.getChildCount(); i++) gameList.getChildAt(i).setEnabled(enabled);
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

    @Override protected void onDestroy() {
        closing = true;
        compilerWorker.shutdownNow();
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
        shape.setCornerRadius(dp(radius));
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
}
