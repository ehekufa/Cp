package dev.cplus.playground;

/** JNI entry points for the native OpenGL ES UI renderer. */
final class GlBridge {
    static {
        System.loadLibrary("cgui_jni");
    }

    private GlBridge() { }

    static native void nativeSurfaceCreated(android.content.res.AssetManager assets);
    static native void nativeSetState(String titles, String output, int controlsMode);
    static native void nativeSetTab(int tab);
    static native void nativeScroll(float delta, int width, int height);
    static native void nativeSetFilter(int filter);
    static native void nativeToggleTheme();
    static native void nativeSetGameMode(boolean enabled);
    static native void nativeSetSnakeSettings(int gridSize, int buttonRoundness);
    static native int[] nativeGetSnakeSettings();
    static native void nativeSetNewYear(int[] config);
    static native int nativeGameTouch(int action, float x, float y, int width, int height);
    static native void nativeClearImages();
    static native int nativeSetImage(int x, int y, int width, int height, int bitmapWidth, int bitmapHeight, int[] argbPixels);
    static native void nativeRender(int width, int height);
    static native int nativeTouch(float x, float y, int width, int height);
}
