package dev.cplus.playground;

/** JNI entry points for the native OpenGL ES UI renderer. */
final class GlBridge {
    static {
        System.loadLibrary("cgui_jni");
    }

    private GlBridge() { }

    static native void nativeSurfaceCreated(android.content.res.AssetManager assets, String fontAssetPath);
    static native void nativeSetState(String titles, String output, int controlsMode);
    static native void nativeRender(int width, int height);
    static native int nativeTouch(float x, float y, int width, int height);
}
