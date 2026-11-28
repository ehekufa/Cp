package dev.cplus.playground;

/** JNI bridge to the shared, platform-neutral cgui core. */
final class CguiBridge {
    static {
        System.loadLibrary("cgui_jni");
    }

    private CguiBridge() { }

    static native String nativeVersion();
}
