package dev.cplus.playground;

import android.app.Activity;
import android.content.res.AssetFileDescriptor;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.media.MediaPlayer;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** Native Android/Java Material-style shell for the C+ catalog, programs, and Snake game. */
public final class MainActivity extends Activity {
    private static final int PRIMARY = 0xff6750a4;
    private static final int ON_PRIMARY = Color.WHITE;
    private static final int PRIMARY_CONTAINER = 0xffeaddff;
    private static final int ON_PRIMARY_CONTAINER = 0xff21005d;
    private static final int SECONDARY_CONTAINER = 0xffe8def8;
    private static final int ON_SECONDARY_CONTAINER = 0xff1d192b;
    private static final int SURFACE = 0xfffef7ff;
    private static final int SURFACE_CONTAINER = 0xfff3edf7;
    private static final int SURFACE_HIGH = 0xffece6f0;
    private static final int ON_SURFACE = 0xff1d1b20;
    private static final int ON_SURFACE_VARIANT = 0xff49454f;
    private static final int MAX_SOURCE_BYTES = 16 * 1024 * 1024;
    private static final int STYLE_MEDIUM = 10;

    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final List<CguiBridge.GameEntry> entries = new ArrayList<>();
    private final List<CguiBridge.UiButton> activeButtons = new ArrayList<>();
    private final List<MediaPlayer> soundPlayers = new ArrayList<>();
    private LinearLayout appBar;
    private LinearLayout contentColumn;
    private SnakeGameView snakeGameView;
    private MediaPlayer musicPlayer;
    private volatile String mainSource;
    private volatile String activeSource;
    private volatile String activePath;
    private volatile boolean destroyed;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().setStatusBarColor(0xff0c111b);
        getWindow().setNavigationBarColor(0xff0c111b);
        buildShell();
        loadMenu();
    }

    private void buildShell() {
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(SURFACE);
        root.setFitsSystemWindows(true);
        setContentView(root);

        appBar = new LinearLayout(this);
        appBar.setGravity(Gravity.CENTER_VERTICAL);
        appBar.setOrientation(LinearLayout.HORIZONTAL);
        appBar.setPadding(dp(20), 0, dp(20), 0);
        appBar.setBackgroundColor(SURFACE_CONTAINER);
        root.addView(appBar, new LinearLayout.LayoutParams(-1, dp(72)));

        contentColumn = new LinearLayout(this);
        contentColumn.setOrientation(LinearLayout.VERTICAL);
        contentColumn.setPadding(dp(20), dp(18), dp(20), dp(12));
        root.addView(contentColumn, new LinearLayout.LayoutParams(-1, 0, 1));

        rebuildAppBar("home", "");
    }

    private void rebuildAppBar(String page, String title) {
        appBar.removeAllViews();
        if (!"home".equals(page)) {
            TextView back = text("‹", 34, PRIMARY, Typeface.NORMAL);
            back.setGravity(Gravity.CENTER);
            back.setContentDescription("Назад к каталогу");
            appBar.addView(back, new LinearLayout.LayoutParams(dp(44), dp(48)));
            back.setOnClickListener(v -> showHome());
        }

        TextView logo = text("C+", 21, Color.WHITE, Typeface.BOLD);
        logo.setGravity(Gravity.CENTER);
        logo.setBackground(circle(PRIMARY));
        LinearLayout.LayoutParams logoParams = new LinearLayout.LayoutParams(dp(48), dp(48));
        if (!"home".equals(page)) logoParams.setMargins(dp(8), 0, 0, 0);
        appBar.addView(logo, logoParams);

        LinearLayout brand = new LinearLayout(this);
        brand.setOrientation(LinearLayout.VERTICAL);
        brand.setGravity(Gravity.CENTER_VERTICAL);
        brand.setPadding(dp(12), 0, 0, 0);
        TextView brandName = text("CpH26NY", 18, ON_SURFACE, STYLE_MEDIUM);
        TextView brandSub = text("C+  ·  OPENGL ES 3.0", 10, ON_SURFACE_VARIANT, Typeface.NORMAL);
        brandSub.setLetterSpacing(0.12f);
        brand.addView(brandName);
        brand.addView(brandSub);
        appBar.addView(brand, new LinearLayout.LayoutParams(0, -2, 1));

        if ("home".equals(page)) {
            TextView year = text("2026", 13, ON_SURFACE_VARIANT, Typeface.NORMAL);
            year.setLetterSpacing(0.18f);
            appBar.addView(year);
        } else {
            TextView pageTitle = text(title, 15, ON_SURFACE_VARIANT, STYLE_MEDIUM);
            pageTitle.setGravity(Gravity.CENTER_VERTICAL | Gravity.RIGHT);
            appBar.addView(pageTitle);
        }
    }

    private void loadMenu() {
        worker.execute(() -> {
            try {
                String source = readProjectSource("main.cp");
                List<CguiBridge.GameEntry> loaded = CguiBridge.listGames(source);
                mainSource = source;
                activeSource = source;
                activePath = "main.cp";
                synchronized (entries) {
                    entries.clear();
                    entries.addAll(loaded);
                }
                runOnUiThread(() -> {
                    if (destroyed) return;
                    showHome();
                    if (loaded.isEmpty()) {
                        CguiBridge.ProgramResult result = CguiBridge.runProgram(source, null);
                        showProgramResult(result);
                    }
                });
            } catch (Exception error) {
                runOnUiThread(() -> showError("Не удалось открыть main.cp", error));
            }
        });
    }

    private void showHome() {
        if (destroyed) return;
        if (snakeGameView != null) {
            snakeGameView.setActive(false);
            snakeGameView = null;
        }
        activePath = "main.cp";
        activeSource = mainSource;
        synchronized (activeButtons) { activeButtons.clear(); }
        rebuildAppBar("home", "");
        contentColumn.removeAllViews();

        boolean wide = getResources().getConfiguration().screenWidthDp >= 700;
        LinearLayout columns = new LinearLayout(this);
        columns.setOrientation(wide ? LinearLayout.HORIZONTAL : LinearLayout.VERTICAL);
        columns.setGravity(Gravity.TOP);
        if (wide) {
            contentColumn.addView(columns, new LinearLayout.LayoutParams(-1, 0, 1));
        } else {
            ScrollView homeScroll = new ScrollView(this);
            homeScroll.setFillViewport(true);
            homeScroll.setClipToPadding(false);
            contentColumn.addView(homeScroll, new LinearLayout.LayoutParams(-1, 0, 1));
            homeScroll.addView(columns, new ScrollView.LayoutParams(-1, -2));
        }

        LinearLayout catalog = new LinearLayout(this);
        catalog.setOrientation(LinearLayout.VERTICAL);
        int columnPad = wide ? dp(10) : 0;
        catalog.setPadding(columnPad, dp(2), wide ? dp(16) : 0, 0);
        LinearLayout.LayoutParams catalogParams = wide
                ? new LinearLayout.LayoutParams(0, -1, 0.98f)
                : new LinearLayout.LayoutParams(-1, -2);
        columns.addView(catalog, catalogParams);

        TextView heading = text("Игры и проекты", 26, ON_SURFACE, Typeface.NORMAL);
        catalog.addView(heading);
        TextView subtitle = text("Выбери программу, чтобы запустить её", 14, ON_SURFACE_VARIANT, Typeface.NORMAL);
        subtitle.setPadding(0, dp(4), 0, dp(18));
        catalog.addView(subtitle);

        ScrollView listScroll = new ScrollView(this);
        listScroll.setFillViewport(false);
        listScroll.setClipToPadding(false);
        catalog.addView(listScroll, new LinearLayout.LayoutParams(-1, wide ? 0 : -2, wide ? 1 : 0));
        LinearLayout list = new LinearLayout(this);
        list.setOrientation(LinearLayout.VERTICAL);
        listScroll.addView(list, new ScrollView.LayoutParams(-1, -2));

        List<CguiBridge.GameEntry> snapshot;
        synchronized (entries) { snapshot = new ArrayList<>(entries); }
        for (int i = 0; i < snapshot.size(); i++) addGameCard(list, snapshot.get(i), i);
        if (snapshot.isEmpty()) {
            TextView empty = text("Пока нет пунктов каталога. Добавь game(\"Название\", \"путь.cp\") в main.cp.", 15, ON_SURFACE_VARIANT, Typeface.NORMAL);
            empty.setPadding(dp(18), dp(22), dp(18), dp(22));
            empty.setBackground(roundRect(SURFACE_HIGH, 18));
            list.addView(empty, marginParams(-1, -2, 0, 0, 0, 12));
        }

        LinearLayout outputColumn = new LinearLayout(this);
        outputColumn.setOrientation(LinearLayout.VERTICAL);
        outputColumn.setPadding(wide ? dp(16) : 0, wide ? dp(6) : dp(18), 0, 0);
        columns.addView(outputColumn, wide
                ? new LinearLayout.LayoutParams(0, -1, 1.02f)
                : new LinearLayout.LayoutParams(-1, -2));
        TextView outputLabel = text("ВЫВОД C+", 12, ON_SURFACE_VARIANT, STYLE_MEDIUM);
        outputLabel.setLetterSpacing(0.13f);
        outputLabel.setPadding(dp(4), 0, 0, dp(10));
        outputColumn.addView(outputLabel);
        LinearLayout welcome = card(SURFACE_HIGH, 18);
        welcome.setPadding(dp(20), dp(20), dp(20), dp(20));
        outputColumn.addView(welcome, new LinearLayout.LayoutParams(-1, -2));
        TextView welcomeTitle = text("Добро пожаловать", 18, ON_SURFACE, STYLE_MEDIUM);
        welcome.addView(welcomeTitle);
        TextView welcomeText = text("Каталог загружен из main.cp. Выбери карточку — программа откроется во встроенном C+ runtime.", 15, ON_SURFACE_VARIANT, Typeface.NORMAL);
        welcomeText.setLineSpacing(dp(4), 1.0f);
        welcomeText.setPadding(0, dp(8), 0, 0);
        welcome.addView(welcomeText);

        LinearLayout facts = new LinearLayout(this);
        facts.setOrientation(LinearLayout.HORIZONTAL);
        outputColumn.addView(facts, marginParams(-1, -2, 0, dp(10), 0, dp(10)));
        addHomeFact(facts, "ПРОЕКТОВ", String.valueOf(snapshot.size()));
        addHomeFact(facts, "СРЕДА", "C+ runtime");

        LinearLayout localInfo = card(SURFACE_CONTAINER, 18);
        localInfo.setPadding(dp(18), dp(16), dp(18), dp(16));
        outputColumn.addView(localInfo, new LinearLayout.LayoutParams(-1, -2));
        TextView localTitle = text("Всё уже внутри приложения", 15, ON_SURFACE, STYLE_MEDIUM);
        localInfo.addView(localTitle);
        TextView localDescription = text("Нативные Android-экраны · работает офлайн · без WebView", 13, ON_SURFACE_VARIANT, Typeface.NORMAL);
        localDescription.setPadding(0, dp(5), 0, 0);
        localInfo.addView(localDescription);

        TextView footer = text("MAIN.CP   ›   GAME(…)   ›   TEST/*.CP", 10, ON_SURFACE_VARIANT, Typeface.NORMAL);
        footer.setLetterSpacing(0.12f);
        footer.setPadding(dp(2), dp(10), 0, 0);
        contentColumn.addView(footer);
    }

    private void addHomeFact(LinearLayout parent, String title, String value) {
        LinearLayout fact = card(PRIMARY_CONTAINER, 16);
        fact.setPadding(dp(14), dp(12), dp(14), dp(12));
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(0, -2, 1);
        if (parent.getChildCount() > 0) params.leftMargin = dp(8);
        parent.addView(fact, params);
        TextView caption = text(title, 10, ON_PRIMARY_CONTAINER, STYLE_MEDIUM);
        caption.setLetterSpacing(0.1f);
        fact.addView(caption);
        TextView detail = text(value, 15, ON_PRIMARY_CONTAINER, STYLE_MEDIUM);
        detail.setPadding(0, dp(3), 0, 0);
        fact.addView(detail);
    }

    private void addGameCard(LinearLayout parent, CguiBridge.GameEntry entry, int index) {
        LinearLayout card = card(SURFACE_HIGH, 18);
        card.setGravity(Gravity.CENTER_VERTICAL);
        card.setPadding(dp(16), dp(14), dp(14), dp(14));
        parent.addView(card, marginParams(-1, -2, 0, 0, 0, dp(10)));
        TextView glyph = text(gameGlyph(entry.title), 20, PRIMARY, STYLE_MEDIUM);
        glyph.setGravity(Gravity.CENTER);
        glyph.setBackground(roundRect(PRIMARY_CONTAINER, 15));
        card.addView(glyph, new LinearLayout.LayoutParams(dp(48), dp(48)));
        LinearLayout details = new LinearLayout(this);
        details.setOrientation(LinearLayout.VERTICAL);
        details.setPadding(dp(14), 0, dp(6), 0);
        card.addView(details, new LinearLayout.LayoutParams(0, -2, 1));
        details.addView(text(entry.title, 16, ON_SURFACE, STYLE_MEDIUM));
        details.addView(text(entry.sourcePath, 13, ON_SURFACE_VARIANT, Typeface.NORMAL));
        TextView arrow = text("›", 27, PRIMARY, Typeface.NORMAL);
        arrow.setGravity(Gravity.CENTER);
        card.addView(arrow, new LinearLayout.LayoutParams(dp(32), dp(42)));
        card.setClickable(true);
        card.setFocusable(true);
        card.setForeground(ripple(0x226750a4, 18));
        card.setOnClickListener(v -> launch(index));
    }

    private static String gameGlyph(String title) {
        String lower = title.toLowerCase(java.util.Locale.ROOT);
        if (lower.contains("змей")) return "↗";
        if (lower.contains("снеж")) return "❄";
        if (lower.contains("медиа") || lower.contains("изображ")) return "♫";
        return "C+";
    }

    private void launch(int index) {
        final CguiBridge.GameEntry entry;
        synchronized (entries) {
            if (index < 0 || index >= entries.size()) return;
            entry = entries.get(index);
        }
        showLoading(entry.title);
        worker.execute(() -> {
            try {
                String source = readProjectSource(entry.sourcePath);
                CguiBridge.ProgramResult result = CguiBridge.runProgram(source, null);
                activePath = entry.sourcePath;
                activeSource = source;
                showProgramResult(result);
            } catch (Exception error) {
                runOnUiThread(() -> showError("Не удалось запустить " + entry.title, error));
            }
        });
    }

    private void showLoading(String title) {
        rebuildAppBar("detail", title);
        contentColumn.removeAllViews();
        TextView loading = text("Запускаем " + title + "…", 17, ON_SURFACE_VARIANT, Typeface.NORMAL);
        loading.setGravity(Gravity.CENTER);
        contentColumn.addView(loading, new LinearLayout.LayoutParams(-1, 0, 1));
    }

    private void showProgramResult(CguiBridge.ProgramResult result) {
        if (result.launchSnake) {
            runOnUiThread(this::showSnakeGame);
            return;
        }
        List<CguiBridge.UiButton> buttons = new ArrayList<>(result.buttons);
        synchronized (activeButtons) {
            activeButtons.clear();
            activeButtons.addAll(buttons);
        }
        List<RenderedImage> images = decodeImages(result.images);
        runOnUiThread(() -> {
            if (destroyed) return;
            showProgramPage(result, buttons, images);
            for (CguiBridge.AudioCommand command : result.audio) playAudio(command);
        });
    }

    private void showProgramPage(CguiBridge.ProgramResult result, List<CguiBridge.UiButton> buttons, List<RenderedImage> images) {
        String title = activePath == null ? "Программа" : activePath.substring(activePath.lastIndexOf('/') + 1);
        rebuildAppBar("detail", title);
        contentColumn.removeAllViews();
        LinearLayout page = new LinearLayout(this);
        page.setOrientation(LinearLayout.VERTICAL);
        contentColumn.addView(page, new LinearLayout.LayoutParams(-1, 0, 1));

        TextView eyebrow = text("ВЫВОД C+", 12, ON_SURFACE_VARIANT, STYLE_MEDIUM);
        eyebrow.setLetterSpacing(0.14f);
        eyebrow.setPadding(dp(2), 0, 0, dp(10));
        page.addView(eyebrow);
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setClipToPadding(false);
        page.addView(scroll, new LinearLayout.LayoutParams(-1, 0, 1));
        LinearLayout stack = new LinearLayout(this);
        stack.setOrientation(LinearLayout.VERTICAL);
        scroll.addView(stack, new ScrollView.LayoutParams(-1, -2));

        LinearLayout outputCard = card(SURFACE_HIGH, 18);
        outputCard.setPadding(dp(20), dp(18), dp(20), dp(18));
        stack.addView(outputCard, marginParams(-1, -2, 0, 0, 0, dp(12)));
        for (String label : result.labels) {
            TextView line = text(label, 18, ON_SURFACE, STYLE_MEDIUM);
            line.setPadding(0, 0, 0, dp(8));
            outputCard.addView(line);
        }
        String output = result.text == null ? "" : result.text.trim();
        TextView outputText = text(output.isEmpty() ? "Программа завершилась без текстового вывода." : output, 16, ON_SURFACE, Typeface.NORMAL);
        outputText.setLineSpacing(dp(5), 1.0f);
        outputText.setTextIsSelectable(true);
        outputCard.addView(outputText);

        for (RenderedImage image : images) {
            LinearLayout imageCard = card(SURFACE_HIGH, 18);
            imageCard.setPadding(dp(12), dp(12), dp(12), dp(12));
            stack.addView(imageCard, marginParams(-1, -2, 0, 0, 0, dp(12)));
            ImageView preview = new ImageView(this);
            preview.setImageBitmap(image.bitmap);
            preview.setScaleType(ImageView.ScaleType.FIT_CENTER);
            preview.setAdjustViewBounds(true);
            imageCard.addView(preview, new LinearLayout.LayoutParams(-1, dp(240)));
        }

        if (!buttons.isEmpty()) {
            TextView actionLabel = text("ДЕЙСТВИЯ", 12, ON_SURFACE_VARIANT, STYLE_MEDIUM);
            actionLabel.setLetterSpacing(0.14f);
            actionLabel.setPadding(dp(2), dp(5), 0, dp(8));
            stack.addView(actionLabel);
            for (int i = 0; i < buttons.size(); i++) {
                final int buttonIndex = i;
                CguiBridge.UiButton action = buttons.get(i);
                Button button = materialButton(action.label, i == 0);
                stack.addView(button, marginParams(-1, dp(50), 0, 0, 0, dp(8)));
                button.setOnClickListener(v -> handleUiAction(buttonIndex));
            }
        }
        TextView footer = text("C+ RUNTIME   ·   " + title.toUpperCase(java.util.Locale.ROOT), 10, ON_SURFACE_VARIANT, Typeface.NORMAL);
        footer.setLetterSpacing(0.1f);
        footer.setPadding(dp(2), dp(10), 0, 0);
        contentColumn.addView(footer);
    }

    private void showSnakeGame() {
        runOnUiThread(() -> {
            if (destroyed) return;
            rebuildAppBar("detail", "Змейка");
            contentColumn.removeAllViews();

            LinearLayout scoreCard = card(SURFACE_CONTAINER, 20);
            scoreCard.setOrientation(LinearLayout.HORIZONTAL);
            scoreCard.setGravity(Gravity.CENTER_VERTICAL);
            scoreCard.setPadding(dp(18), dp(10), dp(18), dp(10));
            contentColumn.addView(scoreCard, new LinearLayout.LayoutParams(-1, dp(58)));
            LinearLayout scoreText = new LinearLayout(this);
            scoreText.setOrientation(LinearLayout.VERTICAL);
            TextView scoreCaption = text("СЧЁТ", 10, ON_SURFACE_VARIANT, STYLE_MEDIUM);
            scoreCaption.setLetterSpacing(0.12f);
            TextView scoreValue = text("0", 18, PRIMARY, STYLE_MEDIUM);
            scoreText.addView(scoreCaption);
            scoreText.addView(scoreValue);
            scoreCard.addView(scoreText, new LinearLayout.LayoutParams(dp(68), -2));
            TextView instruction = text("Свайпай по полю или используй стрелки", 13, ON_SURFACE_VARIANT, Typeface.NORMAL);
            scoreCard.addView(instruction, new LinearLayout.LayoutParams(0, -2, 1));

            FrameLayout gameArea = new FrameLayout(this);
            LinearLayout.LayoutParams areaParams = new LinearLayout.LayoutParams(-1, 0, 1);
            areaParams.topMargin = dp(14);
            areaParams.bottomMargin = dp(10);
            contentColumn.addView(gameArea, areaParams);
            SnakeGameView game = new SnakeGameView(this);
            snakeGameView = game;
            game.setOnScoreChanged(score -> runOnUiThread(() -> scoreValue.setText(String.valueOf(score))));
            gameArea.addView(game, new FrameLayout.LayoutParams(-1, -1));
            game.requestFocus();

            LinearLayout controls = new LinearLayout(this);
            controls.setOrientation(LinearLayout.VERTICAL);
            controls.setGravity(Gravity.CENTER);
            contentColumn.addView(controls, new LinearLayout.LayoutParams(-1, dp(128)));
            addDpadRow(controls, game, 0);
            addDpadRow(controls, game, 1);
            addDpadRow(controls, game, 2);
        });
    }

    private void addDpadRow(LinearLayout parent, SnakeGameView game, int row) {
        LinearLayout line = new LinearLayout(this);
        line.setGravity(Gravity.CENTER);
        parent.addView(line, new LinearLayout.LayoutParams(-1, dp(40)));
        if (row == 1) addDirectionButton(line, "←", SnakeGameView.LEFT, game);
        else if (row == 0) line.addView(new View(this), new LinearLayout.LayoutParams(dp(48), dp(38)));
        else line.addView(new View(this), new LinearLayout.LayoutParams(dp(48), dp(38)));

        if (row == 0) addDirectionButton(line, "↑", SnakeGameView.UP, game);
        else if (row == 1) {
            TextView center = text("•", 20, PRIMARY, STYLE_MEDIUM);
            center.setGravity(Gravity.CENTER);
            line.addView(center, new LinearLayout.LayoutParams(dp(48), dp(38)));
        }
        else addDirectionButton(line, "↓", SnakeGameView.DOWN, game);

        if (row == 1) addDirectionButton(line, "→", SnakeGameView.RIGHT, game);
        else line.addView(new View(this), new LinearLayout.LayoutParams(dp(48), dp(38)));
    }

    private void addDirectionButton(LinearLayout row, String label, int direction, SnakeGameView game) {
        TextView button = text(label, 20, PRIMARY, STYLE_MEDIUM);
        button.setGravity(Gravity.CENTER);
        button.setBackground(ripple(0x226750a4, 14));
        button.setContentDescription("Направление " + label);
        row.addView(button, new LinearLayout.LayoutParams(dp(48), dp(38)));
        button.setOnClickListener(v -> game.changeDirection(direction));
    }

    private void handleUiAction(int index) {
        final CguiBridge.UiButton button;
        synchronized (activeButtons) {
            if (index < 0 || index >= activeButtons.size()) return;
            button = activeButtons.get(index);
        }
        String source = activeSource;
        if (source == null) return;
        showLoading(button.label);
        worker.execute(() -> showProgramResult(CguiBridge.runProgram(source, button.id)));
    }

    private List<RenderedImage> decodeImages(List<CguiBridge.ImageCommand> commands) {
        List<RenderedImage> decoded = new ArrayList<>();
        long totalPixels = 0;
        for (CguiBridge.ImageCommand command : commands) {
            try (InputStream input = getAssets().open(command.path)) {
                BitmapFactory.Options options = new BitmapFactory.Options();
                options.inJustDecodeBounds = true;
                BitmapFactory.decodeStream(input, null, options);
                if (options.outWidth <= 0 || options.outHeight <= 0 || options.outWidth > 8192 || options.outHeight > 8192)
                    throw new IllegalArgumentException("размер изображения должен быть не больше 8192×8192");
                totalPixels += (long) options.outWidth * options.outHeight;
                if (totalPixels > 16L * 1024 * 1024) throw new IllegalArgumentException("лимит изображений 16 мегапикселей превышен");
                Bitmap bitmap;
                try (InputStream pixels = getAssets().open(command.path)) { bitmap = BitmapFactory.decodeStream(pixels); }
                if (bitmap == null) throw new IllegalArgumentException("формат изображения не поддерживается");
                decoded.add(new RenderedImage(command.path, command.x, command.y, command.width, command.height, bitmap));
            } catch (Exception error) {
                android.util.Log.w("CpH26NY", "Не удалось открыть изображение " + command.path, error);
            }
        }
        return decoded;
    }

    private void playAudio(CguiBridge.AudioCommand command) {
        if ("STOP_MUSIC".equals(command.kind)) {
            releasePlayer(musicPlayer);
            musicPlayer = null;
        } else if ("MUSIC".equals(command.kind)) {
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
            android.util.Log.w("CpH26NY", "Не удалось воспроизвести " + path, error);
            return null;
        }
    }

    private static void releasePlayer(MediaPlayer player) {
        if (player == null) return;
        try { player.stop(); } catch (IllegalStateException ignored) { }
        try { player.release(); } catch (RuntimeException ignored) { }
    }

    private void showError(String title, Exception error) {
        rebuildAppBar("detail", title);
        contentColumn.removeAllViews();
        TextView message = text(error.getMessage() == null ? "Неизвестная ошибка" : error.getMessage(), 15, ON_SURFACE_VARIANT, Typeface.NORMAL);
        message.setPadding(dp(18), dp(18), dp(18), dp(18));
        message.setBackground(roundRect(SURFACE_HIGH, 18));
        contentColumn.addView(message, new LinearLayout.LayoutParams(-1, -2));
        Toast.makeText(this, title, Toast.LENGTH_SHORT).show();
    }

    private static final class RenderedImage {
        final String path;
        final int x, y, width, height;
        final Bitmap bitmap;
        RenderedImage(String path, int x, int y, int width, int height, Bitmap bitmap) {
            this.path = path; this.x = x; this.y = y; this.width = width; this.height = height; this.bitmap = bitmap;
        }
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
            } else expanded.append(line).append('\n');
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
                if (segments.isEmpty()) throw new IllegalArgumentException("путь выходит за пределы проекта");
                segments.remove(segments.size() - 1);
            } else segments.add(segment);
        }
        if (segments.isEmpty()) throw new IllegalArgumentException("путь к файлу пуст");
        StringBuilder normalized = new StringBuilder();
        for (String segment : segments) {
            if (normalized.length() > 0) normalized.append('/');
            normalized.append(segment);
        }
        return normalized.toString();
    }

    private String readAsset(String path) throws Exception {
        try (InputStream input = getAssets().open(path); ByteArrayOutputStream bytes = new ByteArrayOutputStream()) {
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

    private LinearLayout card(int color, int radiusDp) {
        LinearLayout view = new LinearLayout(this);
        view.setOrientation(LinearLayout.VERTICAL);
        view.setBackground(roundRect(color, radiusDp));
        return view;
    }

    private Button materialButton(String label, boolean primary) {
        Button button = new Button(this);
        button.setText(label);
        button.setTextSize(15);
        button.setAllCaps(false);
        button.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        button.setTextColor(primary ? ON_PRIMARY : ON_SECONDARY_CONTAINER);
        button.setBackground(roundRect(primary ? PRIMARY : SECONDARY_CONTAINER, 18));
        button.setElevation(dp(1));
        return button;
    }

    private TextView text(String value, float sp, int color, int style) {
        TextView view = new TextView(this);
        view.setText(value);
        view.setTextSize(sp);
        view.setTextColor(color);
        view.setTypeface(style == STYLE_MEDIUM ? Typeface.create("sans-serif-medium", Typeface.NORMAL) : Typeface.DEFAULT,
                style == STYLE_MEDIUM ? Typeface.NORMAL : style);
        return view;
    }

    private GradientDrawable roundRect(int color, int radiusDp) {
        GradientDrawable shape = new GradientDrawable();
        shape.setColor(color);
        shape.setCornerRadius(dp(radiusDp));
        return shape;
    }

    private GradientDrawable circle(int color) {
        GradientDrawable shape = new GradientDrawable();
        shape.setColor(color);
        shape.setShape(GradientDrawable.OVAL);
        return shape;
    }

    private android.graphics.drawable.Drawable ripple(int color, int radiusDp) {
        return new android.graphics.drawable.RippleDrawable(android.content.res.ColorStateList.valueOf(color), roundRect(Color.TRANSPARENT, radiusDp), null);
    }

    private LinearLayout.LayoutParams marginParams(int width, int height, int left, int top, int right, int bottom) {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(width, height);
        params.setMargins(left, top, right, bottom);
        return params;
    }

    private int dp(float value) { return Math.round(value * getResources().getDisplayMetrics().density); }

    @Override protected void onPause() {
        if (snakeGameView != null) snakeGameView.setActive(false);
        super.onPause();
    }

    @Override protected void onResume() {
        super.onResume();
        if (snakeGameView != null) snakeGameView.setActive(true);
    }

    @Override public void onBackPressed() {
        if (!"main.cp".equals(activePath)) {
            showHome();
            return;
        }
        super.onBackPressed();
    }

    @Override protected void onDestroy() {
        destroyed = true;
        worker.shutdownNow();
        releasePlayer(musicPlayer);
        musicPlayer = null;
        for (MediaPlayer player : new ArrayList<>(soundPlayers)) releasePlayer(player);
        soundPlayers.clear();
        super.onDestroy();
    }
}
