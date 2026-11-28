package dev.cplus.playground;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/** JNI bridge to the shared, platform-neutral cgui core. */
final class CguiBridge {
    static {
        System.loadLibrary("cgui_jni");
    }

    private CguiBridge() { }

    static native String nativeVersion();
    private static native byte[] nativeRunUtf8(byte[] source);
    private static native byte[] nativeListGamesUtf8(byte[] source);

    static final class GameEntry {
        final String title;
        final String sourcePath;

        GameEntry(String title, String sourcePath) {
            this.title = title;
            this.sourcePath = sourcePath;
        }
    }

    static List<GameEntry> listGames(String mainSource) {
        byte[] output = nativeListGamesUtf8(mainSource.getBytes(StandardCharsets.UTF_8));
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

    static String runSource(String source) {
        byte[] output = nativeRunUtf8(source.getBytes(StandardCharsets.UTF_8));
        return output == null ? "Ошибка: не удалось связаться с C+ runtime." : new String(output, StandardCharsets.UTF_8);
    }
}
