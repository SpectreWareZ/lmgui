package com.lm.gui;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.MediaStore;
import android.os.ParcelFileDescriptor;
import android.util.Log;

import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStream;

/** Writes a diagnostic log to Download/lmgui_diag.txt (visible from any file manager). */
final class Diag {
    private static final String TAG = "LMGUI";
    private static ContentResolver resolver;
    private static Uri uri;
    private static File fallbackFile;
    private static File mediaLogFile;
    private static final StringBuilder buffer = new StringBuilder();

    private Diag() {}

    static synchronized void init(Context ctx) {
        if (uri != null || fallbackFile != null || mediaLogFile != null) return;
        try {
            File[] mediaDirs = ctx.getExternalMediaDirs();
            if (mediaDirs != null && mediaDirs.length > 0 && mediaDirs[0] != null) {
                File dir = new File(mediaDirs[0], "lmgui");
                if (!dir.exists()) dir.mkdirs();
                mediaLogFile = new File(dir, "lmgui_diag.txt");
            }
            resolver = ctx.getContentResolver();
            if (Build.VERSION.SDK_INT >= 29) {
                ContentValues v = new ContentValues();
                v.put(MediaStore.Downloads.DISPLAY_NAME, "lmgui_diag.txt");
                v.put(MediaStore.Downloads.MIME_TYPE, "text/plain");
                v.put(MediaStore.Downloads.RELATIVE_PATH, Environment.DIRECTORY_DOWNLOADS);
                uri = resolver.insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI, v);
            }
            if (uri == null) {
                File dir = ctx.getExternalFilesDir(null);
                fallbackFile = new File(dir != null ? dir : ctx.getFilesDir(), "lmgui_diag.txt");
            }
        } catch (Throwable t) {
            Log.e(TAG, "diag init failed", t);
        }
    }

    static synchronized Uri openCrashFdTarget(Context ctx) {
        try {
            ContentResolver cr = ctx.getContentResolver();
            if (Build.VERSION.SDK_INT >= 29) {
                ContentValues v = new ContentValues();
                v.put(MediaStore.Downloads.DISPLAY_NAME, "lmgui_crash.txt");
                v.put(MediaStore.Downloads.MIME_TYPE, "text/plain");
                v.put(MediaStore.Downloads.RELATIVE_PATH, Environment.DIRECTORY_DOWNLOADS);
                return cr.insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI, v);
            }
        } catch (Throwable t) {
            Log.e(TAG, "crash target failed", t);
        }
        return null;
    }

    static synchronized int openCrashFd(Context ctx) {
        try {
            File[] mediaDirs = ctx.getExternalMediaDirs();
            if (mediaDirs != null && mediaDirs.length > 0 && mediaDirs[0] != null) {
                File dir = new File(mediaDirs[0], "lmgui");
                if (!dir.exists()) dir.mkdirs();
                File f = new File(dir, "lmgui_crash.txt");
                ParcelFileDescriptor pfd = ParcelFileDescriptor.open(f,
                        ParcelFileDescriptor.MODE_CREATE | ParcelFileDescriptor.MODE_WRITE_ONLY
                                | ParcelFileDescriptor.MODE_APPEND);
                if (pfd != null) return pfd.detachFd();
            }
            Uri u = openCrashFdTarget(ctx);
            if (u != null) {
                android.os.ParcelFileDescriptor pfd = ctx.getContentResolver().openFileDescriptor(u, "w");
                if (pfd != null) return pfd.detachFd();
            }
        } catch (Throwable t) {
            Log.e(TAG, "openCrashFd failed", t);
        }
        return -1;
    }

    static synchronized void d(String msg) {
        buffer.append(msg).append('\n');
        Log.i(TAG, msg);
        flush();
    }

    static synchronized void flush() {
        try {
            if (mediaLogFile != null) {
                File parent = mediaLogFile.getParentFile();
                if (parent != null && !parent.exists()) parent.mkdirs();
                FileOutputStream fos = new FileOutputStream(mediaLogFile, false);
                fos.write(buffer.toString().getBytes("UTF-8"));
                fos.close();
            } else if (uri != null) {
                OutputStream os = resolver.openOutputStream(uri, "wt");
                if (os != null) {
                    os.write(buffer.toString().getBytes("UTF-8"));
                    os.close();
                }
            } else if (fallbackFile != null) {
                FileOutputStream fos = new FileOutputStream(fallbackFile, false);
                fos.write(buffer.toString().getBytes("UTF-8"));
                fos.close();
            }
        } catch (Throwable t) {
            Log.e(TAG, "flush failed", t);
        }
    }

    static void installUncaughtHandler() {
        final Thread.UncaughtExceptionHandler prev = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler() {
            @Override
            public void uncaughtException(Thread t, Throwable e) {
                d("FATAL thread=" + t.getName() + " error=" + Log.getStackTraceString(e));
                flush();
                try { Thread.sleep(250); } catch (InterruptedException ignored) {}
                if (prev != null) prev.uncaughtException(t, e);
            }
        });
    }
}
