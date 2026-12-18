package com.lm.gui;

import android.app.Activity;
import android.content.Context;
import android.content.res.AssetManager;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.PixelFormat;
import android.os.Handler;
import android.os.Looper;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.ViewGroup;
import android.widget.FrameLayout;

import java.io.InputStream;
import java.lang.reflect.Field;

/**
 * In-game host for the LMGUI overlay. Injected into the game process through
 * libmain.so; polls UnityPlayer.currentActivity and mounts a transparent
 * SurfaceView on top of the Unity view inside the activity's own content
 * frame. Touches outside the menu panel fall through to the game.
 */
public final class WwhHost implements LmBridge {

    private static final String[] ASSETS = {
            "logo.png", "header_bg.png", "card_bg.png", "notice_bg.png",
            "icon_aim.png", "icon_esp.png", "icon_mem.png", "icon_set.png"
    };

    private static Handler handler;
    private static Activity lastActivity;
    private static OverlayView view;
    private static final int[] touchRect = new int[4];
    private static int pollMiss = 0;
    private static boolean attachedLogged = false;

    private WwhHost() {}

    static void log(String msg) {
        try { LmNative.nativeDiag(msg); } catch (Throwable ignored) {}
    }

    public static void install() {
        if (handler == null) {
            handler = new Handler(Looper.getMainLooper());
        }
        log("host install scheduled");
        handler.post(new Runnable() {
            @Override public void run() { poll(); }
        });
    }

    private static void poll() {
        try {
            Activity activity = currentUnityActivity();
            if (activity != null) {
                attach(activity);
            } else {
                pollMiss = Math.min(pollMiss + 1, 50);
            }
        } catch (Throwable t) {
            log("poll throw " + t);
        }
        if (handler != null) {
            handler.postDelayed(new Runnable() {
                @Override public void run() { poll(); }
            }, 200);
        }
    }

    private static Activity currentUnityActivity() {
        try {
            Class<?> cls = Class.forName("com.unity3d.player.UnityPlayer");
            Field f = cls.getDeclaredField("currentActivity");
            f.setAccessible(true);
            Object v = f.get(null);
            return v instanceof Activity ? (Activity) v : null;
        } catch (Throwable t) {
            return null;
        }
    }

    private static void attach(Activity activity) {
        ViewGroup content = activity.findViewById(android.R.id.content);
        if (content == null || content.getChildCount() == 0) {
            return; // Unity content not set yet
        }
        if (activity == lastActivity && view != null && view.getParent() != null) {
            if (!attachedLogged) { log("host already attached"); attachedLogged = true; }
            return;
        }
        try {
            if (view != null && view.getParent() instanceof ViewGroup) {
                ((ViewGroup) view.getParent()).removeView(view);
            }
        } catch (Throwable ignored) {
        }
        try {
            view = new OverlayView(activity);
            lastActivity = activity;
            attachedLogged = false;
            content.addView(view, new FrameLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT,
                    ViewGroup.LayoutParams.MATCH_PARENT));
            log("host attached to " + activity.getClass().getName() + " children=" + content.getChildCount());
        } catch (Throwable t) {
            log("attach throw " + t);
        }
    }

    private static final class OverlayView extends SurfaceView implements SurfaceHolder.Callback {
        private final Context context;
        private boolean capturing;

        OverlayView(Context c) {
            super(c);
            context = c;
            setZOrderOnTop(true);
            getHolder().setFormat(PixelFormat.TRANSLUCENT);
            getHolder().addCallback(this);
        }

        @Override
        public void surfaceCreated(SurfaceHolder holder) {
            try {
                log("surfaceCreated enter");
                LmNative.nativeSetBridge(WwhHost.thisInstance());
                LmNative.nativeStart(holder.getSurface(),
                        getResources().getDisplayMetrics().density);
                AssetManager am = context.getAssets();
                for (String name : ASSETS) {
                    InputStream in = null;
                    Bitmap bmp = null;
                    try {
                        in = am.open("lm/" + name);
                        bmp = BitmapFactory.decodeStream(in);
                        if (bmp != null) {
                            int bw = bmp.getWidth();
                            int bh = bmp.getHeight();
                            int[] px = new int[bw * bh];
                            bmp.getPixels(px, 0, bw, 0, 0, bw, bh);
                            LmNative.nativeUploadPixels(name, bw, bh, px);
                        }
                    } catch (Throwable ignored) {
                    } finally {
                        try { if (in != null) in.close(); } catch (Throwable ignored) {}
                        try { if (bmp != null) bmp.recycle(); } catch (Throwable ignored) {}
                    }
                }
                log("surfaceCreated done");
            } catch (Throwable t) {
                log("surfaceCreated throw " + t);
            }
        }

        @Override
        public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        }

        @Override
        public void surfaceDestroyed(SurfaceHolder holder) {
            try {
                log("surfaceDestroyed");
                LmNative.nativeStop();
            } catch (Throwable t) {
                log("surfaceDestroyed throw " + t);
            }
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            final int action = event.getActionMasked();
            if (action == MotionEvent.ACTION_DOWN) {
                capturing = false;
                try {
                    if (LmNative.nativeGetTouchRect(touchRect)
                            && touchRect[2] > touchRect[0] && touchRect[3] > touchRect[1]) {
                        final float x = event.getX();
                        final float y = event.getY();
                        if (x >= touchRect[0] && x <= touchRect[2]
                                && y >= touchRect[1] && y <= touchRect[3]) {
                            capturing = true;
                        }
                    }
                } catch (Throwable ignored) {
                }
                if (!capturing) {
                    return false; // let the game handle the touch
                }
                LmNative.nativeTouch(event.getX(), event.getY(), 0);
                return true;
            }
            if (action == MotionEvent.ACTION_MOVE) {
                if (!capturing) return false;
                LmNative.nativeTouch(event.getX(), event.getY(), 2);
                return true;
            }
            if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_CANCEL) {
                if (!capturing) return false;
                capturing = false;
                LmNative.nativeTouch(event.getX(), event.getY(), 1);
                return true;
            }
            return capturing;
        }
    }

    private static WwhHost bridge;

    static WwhHost thisInstance() {
        if (bridge == null) bridge = new WwhHost();
        return bridge;
    }

    @Override public void onToggle(String key, boolean enabled) {}
    @Override public void onSlider(String key, int value) {}
    @Override public void onRadio(String key, int index) {}
}
