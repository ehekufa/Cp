package dev.cplus.playground;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import java.util.Random;

/** Self-contained Canvas board for the built-in, swipe-controlled Snake game. */
final class SnakeGameView extends View {
    static final int UP = 0, RIGHT = 1, DOWN = 2, LEFT = 3;
    private static final int COLUMNS = 18, ROWS = 20, MAX_CELLS = COLUMNS * ROWS;
    private static final int SURFACE = 0xfffef7ff, BOARD = 0xffece6f0;
    private static final int GRID = 0xffd9d2df, PRIMARY = 0xff6750a4;
    private static final int SNAKE = 0xff4f378b, FOOD = 0xff7d5260;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF shape = new RectF();
    private final int[] bodyX = new int[MAX_CELLS], bodyY = new int[MAX_CELLS];
    private final Random random = new Random();
    private int length, direction, nextDirection, foodX, foodY, score;
    private boolean gameOver;
    private boolean active = true;
    private long lastStep;
    private float touchX, touchY;
    private float cell, boardLeft, boardTop, boardWidth, boardHeight;
    private ScoreListener scoreListener;

    interface ScoreListener { void onScore(int score); }

    SnakeGameView(Context context) {
        super(context);
        setFocusable(true);
        setFocusableInTouchMode(true);
        setContentDescription("Игровое поле Змейка. Управление свайпами.");
        reset();
    }

    void setOnScoreChanged(ScoreListener listener) { scoreListener = listener; }

    void setActive(boolean value) {
        active = value;
        lastStep = System.currentTimeMillis();
        if (active) invalidate();
    }

    void changeDirection(int requested) {
        if (requested < UP || requested > LEFT || gameOver) {
            if (gameOver) reset();
            return;
        }
        if ((requested + 2) % 4 != direction) nextDirection = requested;
        invalidate();
    }

    private void reset() {
        length = 3;
        int y = ROWS / 2;
        bodyX[0] = COLUMNS / 2; bodyX[1] = COLUMNS / 2 - 1; bodyX[2] = COLUMNS / 2 - 2;
        bodyY[0] = bodyY[1] = bodyY[2] = y;
        direction = RIGHT;
        nextDirection = RIGHT;
        score = 0;
        gameOver = false;
        lastStep = System.currentTimeMillis();
        placeFood();
        if (scoreListener != null) scoreListener.onScore(0);
        invalidate();
    }

    private void placeFood() {
        if (length >= MAX_CELLS) { gameOver = true; return; }
        int candidate;
        boolean occupied;
        do {
            candidate = random.nextInt(MAX_CELLS);
            occupied = false;
            for (int i = 0; i < length; i++) {
                if (bodyY[i] * COLUMNS + bodyX[i] == candidate) { occupied = true; break; }
            }
        } while (occupied);
        foodX = candidate % COLUMNS;
        foodY = candidate / COLUMNS;
    }

    private void step() {
        direction = nextDirection;
        int nx = bodyX[0], ny = bodyY[0];
        if (direction == UP) ny--;
        else if (direction == RIGHT) nx++;
        else if (direction == DOWN) ny++;
        else nx--;
        boolean growing = nx == foodX && ny == foodY;
        if (nx < 0 || nx >= COLUMNS || ny < 0 || ny >= ROWS) { gameOver = true; return; }
        int checkLength = length - (growing ? 0 : 1);
        for (int i = 0; i < checkLength; i++) {
            if (bodyX[i] == nx && bodyY[i] == ny) { gameOver = true; return; }
        }
        if (growing && length < MAX_CELLS) length++;
        for (int i = length - 1; i > 0; i--) { bodyX[i] = bodyX[i - 1]; bodyY[i] = bodyY[i - 1]; }
        bodyX[0] = nx; bodyY[0] = ny;
        if (growing) {
            score++;
            if (scoreListener != null) scoreListener.onScore(score);
            placeFood();
        }
    }

    @Override protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        canvas.drawColor(SURFACE);
        cell = Math.min(getWidth() / (float) COLUMNS, getHeight() / (float) ROWS);
        if (cell <= 0) return;
        boardWidth = cell * COLUMNS;
        boardHeight = cell * ROWS;
        boardLeft = (getWidth() - boardWidth) * 0.5f;
        boardTop = (getHeight() - boardHeight) * 0.5f;
        shape.set(boardLeft, boardTop, boardLeft + boardWidth, boardTop + boardHeight);
        paint.setColor(BOARD);
        canvas.drawRoundRect(shape, cell * 0.8f, cell * 0.8f, paint);

        paint.setColor(GRID);
        paint.setStrokeWidth(Math.max(1f, cell * 0.025f));
        for (int x = 1; x < COLUMNS; x++) {
            float px = boardLeft + x * cell;
            canvas.drawLine(px, boardTop, px, boardTop + boardHeight, paint);
        }
        for (int y = 1; y < ROWS; y++) {
            float py = boardTop + y * cell;
            canvas.drawLine(boardLeft, py, boardLeft + boardWidth, py, paint);
        }

        paint.setColor(FOOD);
        float fx = boardLeft + foodX * cell, fy = boardTop + foodY * cell;
        canvas.drawCircle(fx + cell * 0.5f, fy + cell * 0.5f, cell * 0.34f, paint);
        for (int i = length - 1; i >= 0; i--) {
            float inset = cell * (i == 0 ? 0.1f : 0.16f);
            float left = boardLeft + bodyX[i] * cell + inset;
            float top = boardTop + bodyY[i] * cell + inset;
            shape.set(left, top, left + cell - 2 * inset, top + cell - 2 * inset);
            paint.setColor(i == 0 ? PRIMARY : SNAKE);
            canvas.drawRoundRect(shape, cell * 0.22f, cell * 0.22f, paint);
        }

        long now = System.currentTimeMillis();
        if (active && !gameOver && now - lastStep >= 145) {
            step();
            lastStep = now;
        }
        if (gameOver) drawGameOver(canvas);
        else if (active) postInvalidateDelayed(50);
    }

    private void drawGameOver(Canvas canvas) {
        paint.setColor(0xd9fef7ff);
        canvas.drawRect(boardLeft, boardTop, boardLeft + boardWidth, boardTop + boardHeight, paint);
        float cardWidth = Math.min(getWidth() - dp(24), dp(390));
        float cardHeight = dp(132);
        float left = (getWidth() - cardWidth) * 0.5f;
        float top = getHeight() * 0.5f - cardHeight * 0.5f;
        shape.set(left, top, left + cardWidth, top + cardHeight);
        paint.setColor(0xffeaddff);
        canvas.drawRoundRect(shape, dp(28), dp(28), paint);
        paint.setColor(0xff21005d);
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setTypeface(android.graphics.Typeface.create("sans-serif-medium", 0));
        paint.setTextSize(dp(18));
        canvas.drawText("Игра окончена", getWidth() * 0.5f, top + dp(48), paint);
        paint.setTextSize(dp(13));
        paint.setTypeface(android.graphics.Typeface.create("sans-serif", 0));
        canvas.drawText("Счёт: " + score + "  ·  коснись поля, чтобы начать заново", getWidth() * 0.5f, top + dp(78), paint);
        paint.setTextAlign(Paint.Align.LEFT);
    }

    @Override public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (keyCode == KeyEvent.KEYCODE_DPAD_UP || keyCode == KeyEvent.KEYCODE_W) changeDirection(UP);
        else if (keyCode == KeyEvent.KEYCODE_DPAD_RIGHT || keyCode == KeyEvent.KEYCODE_D) changeDirection(RIGHT);
        else if (keyCode == KeyEvent.KEYCODE_DPAD_DOWN || keyCode == KeyEvent.KEYCODE_S) changeDirection(DOWN);
        else if (keyCode == KeyEvent.KEYCODE_DPAD_LEFT || keyCode == KeyEvent.KEYCODE_A) changeDirection(LEFT);
        else return super.onKeyDown(keyCode, event);
        return true;
    }

    @Override public boolean onTouchEvent(MotionEvent event) {
        switch (event.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                touchX = event.getX(); touchY = event.getY();
                return true;
            case MotionEvent.ACTION_UP:
                float dx = event.getX() - touchX, dy = event.getY() - touchY;
                if (gameOver) { reset(); return true; }
                if (Math.max(Math.abs(dx), Math.abs(dy)) > dp(18)) {
                    if (Math.abs(dx) > Math.abs(dy)) changeDirection(dx > 0 ? RIGHT : LEFT);
                    else changeDirection(dy > 0 ? DOWN : UP);
                }
                return true;
            default:
                return true;
        }
    }

    private float dp(float value) { return value * getResources().getDisplayMetrics().density; }
}
