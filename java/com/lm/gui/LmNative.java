package com.lm.gui;

import android.view.Surface;

public final class LmNative {
    private LmNative() {}

    static {
        System.loadLibrary("lmgui");
    }

    public static native boolean nativeStart(Surface surface, float density);
    public static native void nativeStop();
    public static native void nativeTouch(float x, float y, int action);
    public static native void nativeUploadPixels(String name, int width, int height, int[] pixels);
    public static native void nativeSetBridge(LmBridge bridge);
    public static native void nativeToggleVisible();
    public static native void nativeSetDiagFd(int fd);
    public static native boolean nativeGetTouchRect(int[] out);
}
