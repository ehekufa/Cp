package dev.cplus.playground;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/** JNI bridge to the shared, platform-neutral cgui core. */
final class CguiBridge {
    private static final String UI_SEPARATOR = String.valueOf((char) 0x1e);
    private static volatile String nativeLoadError;

    static {
        try {
            System.loadLibrary("cgui_jni");
        } catch (LinkageError | SecurityException error) {
            nativeLoadError = error.getClass().getSimpleName() + ": " + error.getMessage();
        }
    }

    private CguiBridge() { }

    private static native String nativeVersion();
    private static native byte[] nativeRunUtf8(byte[] source, byte[] eventId);
    private static native byte[] nativeListGamesUtf8(byte[] source);

    static String version() {
        if (nativeLoadError != null) return "RUNTIME ERROR";
        try {
            return nativeVersion();
        } catch (LinkageError error) {
            nativeLoadError = error.getClass().getSimpleName() + ": " + error.getMessage();
            return "RUNTIME ERROR";
        }
    }

    private static void requireNativeRuntime() {
        if (nativeLoadError != null) throw new IllegalStateException("Не загрузился runtime: " + nativeLoadError);
    }

    static final class GameEntry {
        final String title;
        final String sourcePath;

        GameEntry(String title, String sourcePath) {
            this.title = title;
            this.sourcePath = sourcePath;
        }
    }

    static final class UiButton {
        final String id;
        final String label;
        UiButton(String id, String label) { this.id = id; this.label = label; }
    }

    static final class ImageCommand {
        final String path;
        final int x, y, width, height;
        ImageCommand(String path, int x, int y, int width, int height) {
            this.path = path; this.x = x; this.y = y; this.width = width; this.height = height;
        }
    }

    static final class Box3DCommand {
        final int x, y, z, width, height, depth, color;
        Box3DCommand(int x, int y, int z, int width, int height, int depth, int color) {
            this.x = x; this.y = y; this.z = z; this.width = width; this.height = height; this.depth = depth; this.color = color;
        }
    }

    static final class JoystickCommand {
        final String id; final int x, y, size;
        JoystickCommand(String id, int x, int y, int size) { this.id = id; this.x = x; this.y = y; this.size = size; }
    }

    static final class PixelRectCommand {
        final int x, y, width, height;
        final int color;
        PixelRectCommand(int x, int y, int width, int height, int color) {
            this.x = x; this.y = y; this.width = width; this.height = height; this.color = color;
        }
    }

    static final class AudioCommand {
        final String kind;
        final String path;
        AudioCommand(String kind, String path) { this.kind = kind; this.path = path; }
    }

    static final class NewYearScene {
        int treeX, treeY, treeWidth = 220, treeHeight = 340, treeTiers = 4;
        int lightCount, snowCount, snowSpeed = 1;
        boolean branchSnow, star = true, blinkLights, drawTree, drawSnow;
    }

    static final class ProgramResult {
        final String text;
        final List<String> labels;
        final List<UiButton> buttons;
        final List<ImageCommand> images;
        final List<PixelRectCommand> pixelRects;
        final List<Box3DCommand> boxes3d;
        final List<JoystickCommand> joysticks;
        final int sceneWidth, sceneHeight, sceneDepth;
        final boolean hasCamera3d;
        final int cameraX, cameraY, cameraZ, cameraYaw;
        final List<AudioCommand> audio;
        final boolean launchSnake;
        final NewYearScene newYearScene;
        ProgramResult(String text, List<String> labels, List<UiButton> buttons, List<ImageCommand> images, List<AudioCommand> audio, boolean launchSnake) {
            this(text, labels, buttons, images, new ArrayList<>(), new ArrayList<>(), new ArrayList<>(), 0, 0, 0, false, 0, 0, 0, 0, audio, launchSnake, null);
        }
        ProgramResult(String text, List<String> labels, List<UiButton> buttons, List<ImageCommand> images, List<PixelRectCommand> pixelRects, List<Box3DCommand> boxes3d, List<JoystickCommand> joysticks, int sceneWidth, int sceneHeight, int sceneDepth, boolean hasCamera3d, int cameraX, int cameraY, int cameraZ, int cameraYaw, List<AudioCommand> audio, boolean launchSnake, NewYearScene newYearScene) {
            this.text = text; this.labels = labels; this.buttons = buttons; this.images = images; this.pixelRects = pixelRects; this.boxes3d = boxes3d;
            this.joysticks = joysticks; this.sceneWidth = sceneWidth; this.sceneHeight = sceneHeight; this.sceneDepth = sceneDepth;
            this.hasCamera3d = hasCamera3d; this.cameraX = cameraX; this.cameraY = cameraY; this.cameraZ = cameraZ; this.cameraYaw = cameraYaw;
            this.audio = audio; this.launchSnake = launchSnake; this.newYearScene = newYearScene;
        }
    }

    static List<GameEntry> listGames(String mainSource) {
        requireNativeRuntime();
        final byte[] output;
        try {
            output = nativeListGamesUtf8(mainSource.getBytes(StandardCharsets.UTF_8));
        } catch (LinkageError error) {
            nativeLoadError = error.getClass().getSimpleName() + ": " + error.getMessage();
            throw new IllegalStateException("Не удалось вызвать runtime: " + nativeLoadError, error);
        }
        if (output == null) throw new IllegalStateException("Не удалось прочитать меню main.cp.");
        String encoded = new String(output, StandardCharsets.UTF_8);
        if (encoded.startsWith("Ошибка:")) throw new IllegalArgumentException(encoded);
        List<GameEntry> result = new ArrayList<>();
        for (String line : encoded.split("\\n")) {
            if (line.isEmpty()) continue;
            String[] fields = line.split("\\t", -1);
            if (fields.length != 2) throw new IllegalArgumentException("Повреждена запись game(...) в main.cp.");
            result.add(new GameEntry(decodeHex(fields[0]), decodeHex(fields[1])));
        }
        return result;
    }

    private static String decodeHex(String value) {
        if ((value.length() & 1) != 0) throw new IllegalArgumentException("Некорректное hex-значение меню.");
        byte[] decoded = new byte[value.length() / 2];
        for (int i = 0; i < decoded.length; i++) {
            int high = Character.digit(value.charAt(i * 2), 16);
            int low = Character.digit(value.charAt(i * 2 + 1), 16);
            if (high < 0 || low < 0) throw new IllegalArgumentException("Некорректное hex-значение меню.");
            decoded[i] = (byte) ((high << 4) | low);
        }
        return new String(decoded, StandardCharsets.UTF_8);
    }

    static String runSource(String source) { return runProgram(source, null).text; }

    static ProgramResult runProgram(String source, String eventId) {
        try {
            requireNativeRuntime();
            byte[] event = eventId == null ? null : eventId.getBytes(StandardCharsets.UTF_8);
            byte[] output = nativeRunUtf8(source.getBytes(StandardCharsets.UTF_8), event);
            if (output == null) return new ProgramResult("Ошибка: не удалось связаться с runtime.", new ArrayList<>(), new ArrayList<>(), new ArrayList<>(), new ArrayList<>(), false);
            return parseProgramResult(new String(output, StandardCharsets.UTF_8));
        } catch (LinkageError | IllegalStateException error) {
            nativeLoadError = error.getClass().getSimpleName() + ": " + error.getMessage();
            return new ProgramResult("Ошибка загрузки runtime: " + nativeLoadError, new ArrayList<>(), new ArrayList<>(), new ArrayList<>(), new ArrayList<>(), false);
        }
    }

    private static ProgramResult parseProgramResult(String raw) {
        List<String> labels = new ArrayList<>();
        List<UiButton> buttons = new ArrayList<>();
        List<ImageCommand> images = new ArrayList<>();
        List<PixelRectCommand> pixelRects = new ArrayList<>();
        List<Box3DCommand> boxes3d = new ArrayList<>();
        List<JoystickCommand> joysticks = new ArrayList<>();
        int sceneWidth = 0, sceneHeight = 0, sceneDepth = 0;
        boolean hasCamera3d = false;
        int cameraX = 0, cameraY = 0, cameraZ = 0, cameraYaw = 0;
        List<AudioCommand> audio = new ArrayList<>();
        boolean launchSnake = false;
        NewYearScene newYearScene = new NewYearScene();
        boolean hasNewYearScene = false;
        StringBuilder text = new StringBuilder();
        for (String line : raw.split("\\n", -1)) {
            if (line.startsWith(UI_SEPARATOR + "LABEL\t")) {
                labels.add(decodeHex(line.substring(UI_SEPARATOR.length() + 6)));
            } else if (line.startsWith(UI_SEPARATOR + "BUTTON\t")) {
                String[] fields = line.substring(UI_SEPARATOR.length() + 7).split("\\t", -1);
                if (fields.length != 2) throw new IllegalArgumentException("Повреждена запись button(...) в UI IR.");
                buttons.add(new UiButton(decodeHex(fields[0]), decodeHex(fields[1])));
            } else if (line.startsWith(UI_SEPARATOR + "IMAGE\t")) {
                String[] fields = line.substring(UI_SEPARATOR.length() + 6).split("\\t", -1);
                if (fields.length != 5) throw new IllegalArgumentException("Повреждена команда image(...) в UI IR.");
                String path = decodeHex(fields[0]);
                if (!isSafeAssetPath(path)) throw new IllegalArgumentException("Небезопасный путь изображения в UI IR.");
                images.add(new ImageCommand(path, Integer.parseInt(fields[1]), Integer.parseInt(fields[2]), Integer.parseInt(fields[3]), Integer.parseInt(fields[4])));
            } else if (line.startsWith(UI_SEPARATOR + "SCENE3D\t")) {
                String[] fields = line.substring(UI_SEPARATOR.length() + 8).split("\\t", -1);
                if (fields.length != 3) throw new IllegalArgumentException("Повреждена команда scene3d в UI IR.");
                sceneWidth = Integer.parseInt(fields[0]); sceneHeight = Integer.parseInt(fields[1]); sceneDepth = Integer.parseInt(fields[2]);
                if (sceneWidth < 1 || sceneHeight < 1 || sceneDepth < 1 || sceneWidth > 32 || sceneHeight > 32 || sceneDepth > 32 || (long) sceneWidth * sceneHeight * sceneDepth > 4096) throw new IllegalArgumentException("Недопустимый объём scene3d.");
                boxes3d.clear(); hasCamera3d = false;
            } else if (line.startsWith(UI_SEPARATOR + "CAMERA3D\t")) {
                String[] fields = line.substring(UI_SEPARATOR.length() + 9).split("\\t", -1);
                if (fields.length != 4 || sceneWidth == 0) throw new IllegalArgumentException("Повреждена команда camera3d в UI IR.");
                cameraX = Integer.parseInt(fields[0]); cameraY = Integer.parseInt(fields[1]);
                cameraZ = Integer.parseInt(fields[2]); cameraYaw = Integer.parseInt(fields[3]);
                if (cameraX < 0 || cameraX >= sceneWidth || cameraY < 0 || cameraY > sceneHeight || cameraZ < 0 || cameraZ >= sceneDepth || cameraYaw < 0 || cameraYaw >= 360) throw new IllegalArgumentException("Недопустимая позиция camera3d в UI IR.");
                hasCamera3d = true;
            } else if (line.startsWith(UI_SEPARATOR + "JOYSTICK\t")) {
                String[] fields = line.substring(UI_SEPARATOR.length() + 9).split("\\t", -1);
                if (fields.length != 4 || joysticks.size() >= 8) throw new IllegalArgumentException("Повреждена команда Joystick в UI IR.");
                int x = Integer.parseInt(fields[0]), y = Integer.parseInt(fields[1]), size = Integer.parseInt(fields[2]);
                String id = decodeHex(fields[3]);
                if (id.isEmpty() || id.getBytes(StandardCharsets.UTF_8).length > 64 || x < 0 || x > 1000 || y < 0 || y > 1000 || size < 24 || size > 512) throw new IllegalArgumentException("Недопустимые параметры Joystick в UI IR.");
                for (JoystickCommand existing : joysticks) if (existing.id.equals(id)) throw new IllegalArgumentException("Повторяющийся purpose/id Joystick в UI IR.");
                joysticks.add(new JoystickCommand(id, x, y, size));
            } else if (line.startsWith(UI_SEPARATOR + "BOX3D\t")) {
                String[] fields = line.substring(UI_SEPARATOR.length() + 6).split("\\t", -1);
                if (fields.length != 7 || boxes3d.size() >= 1024 || sceneWidth == 0) throw new IllegalArgumentException("Повреждена команда box3d в UI IR.");
                int x = Integer.parseInt(fields[0]), y = Integer.parseInt(fields[1]), z = Integer.parseInt(fields[2]);
                int w = Integer.parseInt(fields[3]), h = Integer.parseInt(fields[4]), d = Integer.parseInt(fields[5]);
                int color = (int) Long.parseLong(fields[6], 16);
                if (x < 0 || y < 0 || z < 0 || w <= 0 || h <= 0 || d <= 0 || (long) x + w > sceneWidth || (long) y + h > sceneHeight || (long) z + d > sceneDepth || color < 0 || color > 0xffffff) throw new IllegalArgumentException("Недопустимые параметры box3d в UI IR.");
                boxes3d.add(new Box3DCommand(x, y, z, w, h, d, color));
            } else if (line.startsWith(UI_SEPARATOR + "PIXEL_RECT\t")) {
                String[] fields = line.substring(UI_SEPARATOR.length() + 11).split("\\t", -1);
                if (fields.length != 5 || pixelRects.size() >= 8192) throw new IllegalArgumentException("Повреждена команда pixel_rect(...) в UI IR.");
                int x = Integer.parseInt(fields[0]), y = Integer.parseInt(fields[1]);
                int width = Integer.parseInt(fields[2]), height = Integer.parseInt(fields[3]);
                int color = (int) Long.parseLong(fields[4], 16);
                if (x < -100000 || x > 100000 || y < -100000 || y > 100000 || width <= 0 || width > 4096 || height <= 0 || height > 4096 || color < 0 || color > 0xffffff) throw new IllegalArgumentException("Недопустимые параметры pixel_rect(...) в UI IR.");
                pixelRects.add(new PixelRectCommand(x, y, width, height, color));
            } else if (line.startsWith(UI_SEPARATOR + "SOUND\t") || line.startsWith(UI_SEPARATOR + "MUSIC\t")) {
                boolean music = line.startsWith(UI_SEPARATOR + "MUSIC\t");
                String path = decodeHex(line.substring(UI_SEPARATOR.length() + (music ? 6 : 6)));
                if (!isSafeAssetPath(path)) throw new IllegalArgumentException("Небезопасный путь аудио в UI IR.");
                audio.add(new AudioCommand(music ? "MUSIC" : "SOUND", path));
            } else if (line.equals(UI_SEPARATOR + "STOP_MUSIC")) {
                audio.add(new AudioCommand("STOP_MUSIC", null));
            } else if (line.startsWith(UI_SEPARATOR + "TREE_POS\t")) {
                int[] values = parseSceneInts(line, "TREE_POS", 2);
                newYearScene.treeX = values[0]; newYearScene.treeY = values[1]; hasNewYearScene = true;
            } else if (line.startsWith(UI_SEPARATOR + "TREE_SIZE\t")) {
                int[] values = parseSceneInts(line, "TREE_SIZE", 2);
                newYearScene.treeWidth = values[0]; newYearScene.treeHeight = values[1]; hasNewYearScene = true;
            } else if (line.startsWith(UI_SEPARATOR + "TREE_TIERS\t")) {
                newYearScene.treeTiers = parseSceneInts(line, "TREE_TIERS", 1)[0]; hasNewYearScene = true;
            } else if (line.startsWith(UI_SEPARATOR + "TREE_STYLE\t")) {
                String[] values = sceneFields(line, "TREE_STYLE", 2);
                newYearScene.branchSnow = Boolean.parseBoolean(values[0]); newYearScene.star = Boolean.parseBoolean(values[1]); hasNewYearScene = true;
            } else if (line.startsWith(UI_SEPARATOR + "TREE_LIGHTS\t")) {
                String[] values = sceneFields(line, "TREE_LIGHTS", 2);
                newYearScene.lightCount = Integer.parseInt(values[0]); newYearScene.blinkLights = "blink".equals(values[1]); hasNewYearScene = true;
            } else if (line.equals(UI_SEPARATOR + "TREE_DRAW")) {
                newYearScene.drawTree = true; hasNewYearScene = true;
            } else if (line.startsWith(UI_SEPARATOR + "SNOW_CONFIG\t")) {
                int[] values = parseSceneInts(line, "SNOW_CONFIG", 2);
                newYearScene.snowCount = values[0]; newYearScene.snowSpeed = values[1]; hasNewYearScene = true;
            } else if (line.equals(UI_SEPARATOR + "SNOW_DRAW")) {
                newYearScene.drawSnow = true; hasNewYearScene = true;
            } else if (line.equals(UI_SEPARATOR + "SNAKE")) {
                launchSnake = true;
            } else if (!line.isEmpty()) {
                text.append(line).append('\n');
            }
        }
        return new ProgramResult(text.toString(), labels, buttons, images, pixelRects, boxes3d, joysticks, sceneWidth, sceneHeight, sceneDepth, hasCamera3d, cameraX, cameraY, cameraZ, cameraYaw, audio, launchSnake, hasNewYearScene ? newYearScene : null);
    }

    private static String[] sceneFields(String line, String command, int count) {
        String[] fields = line.substring(UI_SEPARATOR.length() + command.length() + 1).split("\\t", -1);
        if (fields.length != count) throw new IllegalArgumentException("Повреждена команда " + command + " новогодней сцены.");
        return fields;
    }

    private static int[] parseSceneInts(String line, String command, int count) {
        String[] fields = sceneFields(line, command, count);
        int[] values = new int[count];
        for (int i = 0; i < count; i++) values[i] = Integer.parseInt(fields[i]);
        return values;
    }

    private static boolean isSafeAssetPath(String path) {
        if (path == null || path.isEmpty() || path.startsWith("/") || path.contains("\\") || path.contains(":")) return false;
        for (String segment : path.split("/", -1)) if (segment.isEmpty() || segment.equals(".") || segment.equals("..")) return false;
        return true;
    }
}
