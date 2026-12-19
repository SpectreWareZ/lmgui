package com.lm.gui;

import android.content.Context;
import android.view.Surface;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;

public final class LmNative {
    private LmNative() {}

    static {
        System.loadLibrary("lmgui");
    }

    /** Copies the bundled medium font and tells native where the preset lives. */
    public static void preparePaths(Context ctx) {
        String fontPath = "";
        File preset = new File(ctx.getFilesDir(), "lmgui_theme_preset.txt");
        try {
            File font = new File(ctx.getFilesDir(), "Roboto-Medium.ttf");
            if (!font.exists() || font.length() < 1000) {
                try (InputStream in = ctx.getAssets().open("lm/Roboto-Medium.ttf");
                     FileOutputStream out = new FileOutputStream(font)) {
                    byte[] buf = new byte[8192];
                    int n;
                    while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
                }
            }
            fontPath = font.getAbsolutePath();
        } catch (Throwable ignored) {
        }
        nativeSetPaths(fontPath, preset.getAbsolutePath());
    }

    public static native void nativeSetPaths(String fontPath, String presetPath);
    public static native boolean nativeStart(Surface surface, float density);
    public static native void nativeStop();
    public static native void nativeTouch(float x, float y, int action);
    public static native void nativeUploadPixels(String name, int width, int height, int[] pixels);
    public static native void nativeSetBridge(LmBridge bridge);
    public static native void nativeToggleVisible();
    public static native void nativeSetDiagFd(int fd);
    public static native boolean nativeGetTouchRect(int[] out);
}
