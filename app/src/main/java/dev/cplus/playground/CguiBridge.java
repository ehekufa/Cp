package dev.cplus.playground;

import java.nio.charset.StandardCharsets;

/** JNI bridge to the shared, platform-neutral cgui core. */
final class CguiBridge {
    static {
        System.loadLibrary("cgui_jni");
    }

    private CguiBridge() { }

    static native String nativeVersion();
    private static native byte[] nativeRunUtf8(byte[] source);

    static String runSource(String source) {
        byte[] output = nativeRunUtf8(source.getBytes(StandardCharsets.UTF_8));
        return output == null ? "Ошибка: не удалось связаться с C+ runtime." : new String(output, StandardCharsets.UTF_8);
    }
}
