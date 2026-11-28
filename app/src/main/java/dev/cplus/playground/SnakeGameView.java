package dev.cplus.playground;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.os.Handler;
import android.os.Looper;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.List;
import java.util.Random;

/** Responsive playable Snake screen with swipe, touch D-pad, and hardware-keyboard input. */
final class SnakeGameView extends View {
    private static final int COLUMNS = 18;
    private static final int ROWS = 20;
    private static final int UP = 0, RIGHT = 1, DOWN = 2, LEFT = 3;
    private static final int[][] DIRECTIONS = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    private static final long STEP_MS = 145;

    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final ArrayDeque<Cell> snake = new ArrayDeque<>();
    private final Random random = new Random();
    private final Handler handler = new Handler(Looper.getMainLooper());
    private final Runnable ticker = new Runnable() {
        @Override public void run() {
            if (!running) return;
            if (!gameOver) step();
            invalidate();
            handler.postDelayed(this, STEP_MS);
        }
    };
    private final Runnable onGames;
    private final RectF menuBounds = new RectF();
    private final RectF[] dpadBounds = {new RectF(), new RectF(), new RectF(), new RectF()};
    private int direction = RIGHT;
    private int nextDirection = RIGHT;
    private int score;
    private Cell food;
    private boolean gameOver;
    private boolean running;
    private float downX, downY;
    private float density;
    private float boardLeft, boardTop, cellSize;

    SnakeGameView(Context context, Runnable onGames) {
        super(context);
        this.onGames = onGames;
        density = getResources().getDisplayMetrics().density;
        setFocusable(true);
        setFocusableInTouchMode(true);
        setLayerType(View.LAYER_TYPE_SOFTWARE, null);
        resetGame();
    }

    void onResumeGame() {
        running = true;
        handler.removeCallbacks(ticker);
        handler.postDelayed(ticker, STEP_MS);
        requestFocus();
    }

    void onPauseGame() {
        running = false;
        handler.removeCallbacks(ticker);
    }

    void dispose() { onPauseGame(); }

    @Override protected void onAttachedToWindow() {
        super.onAttachedToWindow();
        onResumeGame();
    }

    @Override protected void onDetachedFromWindow() {
        onPauseGame();
        super.onDetachedFromWindow();
    }

    private void resetGame() {
        snake.clear();
        int y = ROWS / 2;
        snake.addFirst(new Cell(COLUMNS / 2, y));
        snake.addLast(new Cell(COLUMNS / 2 - 1, y));
        snake.addLast(new Cell(COLUMNS / 2 - 2, y));
        direction = RIGHT;
        nextDirection = RIGHT;
        score = 0;
        gameOver = false;
        placeFood();
        invalidate();
    }

    private void placeFood() {
        List<Cell> empty = new ArrayList<>();
        for (int y = 0; y < ROWS; y++) {
            for (int x = 0; x < COLUMNS; x++) {
                Cell candidate = new Cell(x, y);
                if (!snake.contains(candidate)) empty.add(candidate);
            }
        }
        food = empty.isEmpty() ? null : empty.get(random.nextInt(empty.size()));
        if (food == null) gameOver = true;
    }

    private void step() {
        direction = nextDirection;
        Cell head = snake.peekFirst();
        int[] delta = DIRECTIONS[direction];
        Cell next = new Cell(head.x + delta[0], head.y + delta[1]);
        boolean grow = next.equals(food);
        if (next.x < 0 || next.x >= COLUMNS || next.y < 0 || next.y >= ROWS) {
            gameOver = true;
            return;
        }
        int checked = 0;
        int bodyCount = snake.size() - (grow ? 0 : 1);
        for (Cell segment : snake) {
            if (checked++ >= bodyCount) break;
            if (segment.equals(next)) { gameOver = true; return; }
        }
        snake.addFirst(next);
        if (grow) {
            score++;
            placeFood();
        } else {
            snake.removeLast();
        }
    }

    private void turn(int requested) {
        if (gameOver) return;
        int[] current = DIRECTIONS[direction];
        int[] next = DIRECTIONS[requested];
        if (current[0] + next[0] == 0 && current[1] + next[1] == 0) return;
        nextDirection = requested;
    }

    @Override protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        density = getResources().getDisplayMetrics().density;
        float width = getWidth(), height = getHeight();
        canvas.drawColor(0xff0a1020);
        drawHeader(canvas, width);
        float margin = dp(18);
        float top = dp(78);
        float availableWidth = Math.max(dp(120), width - margin * 2);
        float availableHeight = Math.max(dp(120), height - top - dp(195));
        cellSize = Math.max(dp(7), Math.min(availableWidth / COLUMNS, availableHeight / ROWS));
        float boardWidth = cellSize * COLUMNS;
        float boardHeight = cellSize * ROWS;
        boardLeft = (width - boardWidth) / 2;
        boardTop = top + Math.max(0, (availableHeight - boardHeight) / 2);
        RectF board = new RectF(boardLeft - dp(5), boardTop - dp(5), boardLeft + boardWidth + dp(5), boardTop + boardHeight + dp(5));
        paint.setColor(0xff151f33);
        canvas.drawRoundRect(board, dp(14), dp(14), paint);
        paint.setColor(0xff202d43);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(dp(0.7f));
        for (int x = 0; x <= COLUMNS; x++) {
            float lineX = boardLeft + x * cellSize;
            canvas.drawLine(lineX, boardTop, lineX, boardTop + boardHeight, paint);
        }
        for (int y = 0; y <= ROWS; y++) {
            float lineY = boardTop + y * cellSize;
            canvas.drawLine(boardLeft, lineY, boardLeft + boardWidth, lineY, paint);
        }
        paint.setStyle(Paint.Style.FILL);
        if (food != null) {
            float cx = boardLeft + (food.x + 0.5f) * cellSize;
            float cy = boardTop + (food.y + 0.5f) * cellSize;
            paint.setColor(0xffff6b70);
            canvas.drawCircle(cx, cy, cellSize * 0.35f, paint);
            paint.setColor(0x66ff6b70);
            canvas.drawCircle(cx, cy, cellSize * 0.49f, paint);
            paint.setColor(0xffff6b70);
            canvas.drawCircle(cx, cy, cellSize * 0.35f, paint);
        }
        boolean first = true;
        for (Cell part : snake) {
            float inset = cellSize * (first ? 0.08f : 0.13f);
            RectF segment = new RectF(boardLeft + part.x * cellSize + inset, boardTop + part.y * cellSize + inset,
                    boardLeft + (part.x + 1) * cellSize - inset, boardTop + (part.y + 1) * cellSize - inset);
            paint.setColor(first ? 0xff9ef06a : 0xff64cf82);
            canvas.drawRoundRect(segment, cellSize * 0.28f, cellSize * 0.28f, paint);
            first = false;
        }
        drawDpad(canvas, width, height);
        if (gameOver) drawGameOver(canvas, width, height);
    }

    private void drawHeader(Canvas canvas, float width) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(0xffeaf2ff);
        paint.setTextSize(dp(24));
        paint.setTypeface(android.graphics.Typeface.create("sans-serif", android.graphics.Typeface.BOLD));
        canvas.drawText("ЗМЕЙКА", dp(18), dp(39), paint);
        paint.setColor(0xff9eacc4);
        paint.setTextSize(dp(14));
        paint.setTypeface(android.graphics.Typeface.create("sans-serif-medium", android.graphics.Typeface.NORMAL));
        canvas.drawText("Счёт  " + score, dp(20), dp(61), paint);
        menuBounds.set(width - dp(92), dp(12), width - dp(16), dp(48));
        paint.setColor(0xff23324d);
        canvas.drawRoundRect(menuBounds, dp(18), dp(18), paint);
        paint.setColor(0xffc8d5ed);
        paint.setTextSize(dp(13));
        paint.setTextAlign(Paint.Align.CENTER);
        canvas.drawText("ИГРЫ", menuBounds.centerX(), menuBounds.centerY() + dp(4.5f), paint);
        paint.setTextAlign(Paint.Align.LEFT);
    }

    private void drawDpad(Canvas canvas, float width, float height) {
        float button = dp(52), gap = dp(9), cx = width / 2, cy = height - dp(77);
        dpadBounds[UP].set(cx - button / 2, cy - button - gap, cx + button / 2, cy - gap);
        dpadBounds[LEFT].set(cx - button - gap, cy - button / 2, cx - gap, cy + button / 2);
        dpadBounds[DOWN].set(cx - button / 2, cy, cx + button / 2, cy + button);
        dpadBounds[RIGHT].set(cx + gap, cy - button / 2, cx + gap + button, cy + button / 2);
        paint.setColor(0xff9eacc4);
        paint.setTextSize(dp(12));
        paint.setTypeface(android.graphics.Typeface.create("sans-serif-medium", android.graphics.Typeface.NORMAL));
        paint.setTextAlign(Paint.Align.CENTER);
        canvas.drawText("СВАЙП ИЛИ КНОПКИ", cx, height - dp(148), paint);
        String[] arrows = {"↑", "→", "↓", "←"};
        for (int dir = 0; dir < dpadBounds.length; dir++) {
            RectF bounds = dpadBounds[dir];
            paint.setColor(dir == nextDirection && !gameOver ? 0xff315a56 : 0xff1c2a41);
            canvas.drawRoundRect(bounds, dp(14), dp(14), paint);
            paint.setColor(0xffebf4ff);
            paint.setTextSize(dp(28));
            paint.setTypeface(android.graphics.Typeface.create("sans-serif", android.graphics.Typeface.BOLD));
            canvas.drawText(arrows[dir], bounds.centerX(), bounds.centerY() + dp(10), paint);
        }
        paint.setTextAlign(Paint.Align.LEFT);
    }

    private void drawGameOver(Canvas canvas, float width, float height) {
        paint.setColor(0xb9000000);
        canvas.drawRoundRect(new RectF(dp(28), height / 2 - dp(68), width - dp(28), height / 2 + dp(68)), dp(20), dp(20), paint);
        paint.setColor(0xffffffff);
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setTypeface(android.graphics.Typeface.create("sans-serif", android.graphics.Typeface.BOLD));
        paint.setTextSize(dp(25));
        canvas.drawText("ИГРА ОКОНЧЕНА", width / 2, height / 2 - dp(10), paint);
        paint.setTypeface(android.graphics.Typeface.create("sans-serif", android.graphics.Typeface.NORMAL));
        paint.setTextSize(dp(15));
        canvas.drawText("Счёт: " + score + " · коснись, чтобы начать снова", width / 2, height / 2 + dp(22), paint);
        paint.setTextAlign(Paint.Align.LEFT);
    }

    private float dp(float value) { return value * density; }

    @Override public boolean onTouchEvent(MotionEvent event) {
        switch (event.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                downX = event.getX();
                downY = event.getY();
                return true;
            case MotionEvent.ACTION_UP:
                float x = event.getX(), y = event.getY();
                if (menuBounds.contains(x, y)) { onGames.run(); return true; }
                for (int dir = 0; dir < dpadBounds.length; dir++) {
                    if (dpadBounds[dir].contains(x, y)) { turn(dir); return true; }
                }
                float dx = x - downX, dy = y - downY;
                float threshold = dp(24);
                if (Math.max(Math.abs(dx), Math.abs(dy)) >= threshold) {
                    if (Math.abs(dx) > Math.abs(dy)) turn(dx > 0 ? RIGHT : LEFT);
                    else turn(dy > 0 ? DOWN : UP);
                } else if (gameOver) {
                    resetGame();
                }
                return true;
            default:
                return true;
        }
    }

    @Override public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (keyCode == KeyEvent.KEYCODE_DPAD_UP || keyCode == KeyEvent.KEYCODE_W) { turn(UP); return true; }
        if (keyCode == KeyEvent.KEYCODE_DPAD_RIGHT || keyCode == KeyEvent.KEYCODE_D) { turn(RIGHT); return true; }
        if (keyCode == KeyEvent.KEYCODE_DPAD_DOWN || keyCode == KeyEvent.KEYCODE_S) { turn(DOWN); return true; }
        if (keyCode == KeyEvent.KEYCODE_DPAD_LEFT || keyCode == KeyEvent.KEYCODE_A) { turn(LEFT); return true; }
        if (keyCode == KeyEvent.KEYCODE_ENTER || keyCode == KeyEvent.KEYCODE_SPACE) { if (gameOver) resetGame(); return true; }
        return super.onKeyDown(keyCode, event);
    }

    private static final class Cell {
        final int x, y;
        Cell(int x, int y) { this.x = x; this.y = y; }
        @Override public boolean equals(Object other) {
            if (!(other instanceof Cell)) return false;
            Cell cell = (Cell) other;
            return x == cell.x && y == cell.y;
        }
        @Override public int hashCode() { return x * 31 + y; }
    }
}
