package com.lm.gui;

import android.app.Notification;
import android.app.PendingIntent;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.PixelFormat;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.IBinder;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;

import java.io.IOException;
import java.io.InputStream;

public final class LmOverlayService extends Service implements LmBridge {

    private static final String CHANNEL_ID = "lm_gui_overlay";
    private static final int NOTIFY_ID = 4201;


    private WindowManager windowManager;
    private OverlayView overlayView;
    private View touchGate;
    private WindowManager.LayoutParams touchLp;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private final int[] touchRect = new int[4];
    private final int[] overlayLoc = new int[2];
    private final Runnable touchSync = new Runnable() {
        @Override public void run() {
            if (touchGate == null || touchLp == null) return;
            if (overlayView != null) overlayView.getLocationOnScreen(overlayLoc);
            int x = -2, y = -2, w = 1, h = 1;
            if (LmNative.nativeGetTouchRect(touchRect)
                    && touchRect[2] > touchRect[0] && touchRect[3] > touchRect[1]) {
                // Native UI coordinates start at the overlay surface, which sits
                // inside the display cutout/status-bar insets. WindowManager
                // positions are screen coordinates, so add the surface origin.
                x = overlayLoc[0] + touchRect[0];
                y = overlayLoc[1] + touchRect[1];
                w = touchRect[2] - touchRect[0];
                h = touchRect[3] - touchRect[1];
            }
            if (touchLp.x != x || touchLp.y != y || touchLp.width != w || touchLp.height != h) {
                touchLp.x = x; touchLp.y = y; touchLp.width = w; touchLp.height = h;
                try { windowManager.updateViewLayout(touchGate, touchLp); } catch (Throwable ignored) {}
            }
            handler.postDelayed(this, 50);
        }
    };

    private final class TouchGate extends View {
        TouchGate(Context c) {
            super(c);
            setFocusable(false);
            setBackgroundColor(0x00000000);
        }
        @Override public boolean onTouchEvent(MotionEvent event) {
            // Convert screen touch coordinates into native surface coordinates
            // by subtracting the overlay surface origin (cutout/status inset).
            if (overlayView != null) overlayView.getLocationOnScreen(overlayLoc);
            float nx = event.getRawX() - overlayLoc[0];
            float ny = event.getRawY() - overlayLoc[1];
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    LmNative.nativeTouch(nx, ny, 0);
                    return true;
                case MotionEvent.ACTION_MOVE:
                    LmNative.nativeTouch(nx, ny, 2);
                    return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    LmNative.nativeTouch(nx, ny, 1);
                    return true;
                default:
                    return true;
            }
        }
    }

    private final class OverlayView extends SurfaceView implements SurfaceHolder.Callback {
        OverlayView(Context context) {
            super(context);
            setZOrderOnTop(true);
            getHolder().setFormat(PixelFormat.TRANSLUCENT);
            getHolder().addCallback(this);
        }

        @Override
        public void surfaceCreated(SurfaceHolder holder) {
            LmNative.nativeSetBridge(LmOverlayService.this);
            LmNative.preparePaths(getApplicationContext());
            LmNative.nativeStart(holder.getSurface(), getResources().getDisplayMetrics().density);
            String[] names = null;
            try {
                names = getAssets().list("lm");
            } catch (IOException ignored) {
            }
            if (names != null) for (String name : names) {
                if (!name.endsWith(".png")) continue;
                try (InputStream in = getAssets().open("lm/" + name)) {
                    Bitmap bmp = BitmapFactory.decodeStream(in);
                    if (bmp != null) {
                        int bw = bmp.getWidth();
                        int bh = bmp.getHeight();
                        int[] px = new int[bw * bh];
                        bmp.getPixels(px, 0, bw, 0, 0, bw, bh);
                        LmNative.nativeUploadPixels(name, bw, bh, px);
                        bmp.recycle();
                    }
                } catch (IOException ignored) {
                }
            }
        }

        @Override
        public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {}

        @Override
        public void surfaceDestroyed(SurfaceHolder holder) {
            LmNative.nativeStop();
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            switch (event.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    LmNative.nativeTouch(event.getX(), event.getY(), 0);
                    return true;
                case MotionEvent.ACTION_MOVE:
                    LmNative.nativeTouch(event.getX(), event.getY(), 2);
                    return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    LmNative.nativeTouch(event.getX(), event.getY(), 1);
                    return true;
                default:
                    return true;
            }
        }
    }

    @Override
    public void onCreate() {
        super.onCreate();
        windowManager = (WindowManager) getSystemService(Context.WINDOW_SERVICE);
        startForegroundCompat();
    }

    private void startForegroundCompat() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            NotificationChannel ch = new NotificationChannel(
                    CHANNEL_ID, "LM GUI overlay", NotificationManager.IMPORTANCE_LOW);
            NotificationManager nm = getSystemService(NotificationManager.class);
            if (nm != null) nm.createNotificationChannel(ch);
            Intent stop = new Intent(this, LmOverlayService.class);
            stop.setAction("com.lm.gui.STOP");
            PendingIntent stopPi = PendingIntent.getService(this, 1, stop,
                    PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
            Notification n = new Notification.Builder(this, CHANNEL_ID)
                    .setContentTitle("LM GUI")
                    .setContentText("Panel is running")
                    .setSmallIcon(android.R.drawable.ic_menu_view)
                    .addAction(new Notification.Action.Builder(
                            android.R.drawable.ic_menu_close_clear_cancel,
                            "Stop overlay", stopPi).build())
                    .build();
            startForeground(NOTIFY_ID, n);
        }
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        if (intent != null && "com.lm.gui.STOP".equals(intent.getAction())) {
            stopSelf();
            return START_NOT_STICKY;
        }
        if (overlayView == null) {
            showOverlay();
        }
        return START_STICKY;
    }

    private void showOverlay() {
        overlayView = new OverlayView(this);

        WindowManager.LayoutParams lp = new WindowManager.LayoutParams(
                WindowManager.LayoutParams.MATCH_PARENT,
                WindowManager.LayoutParams.MATCH_PARENT,
                WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                        | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                        | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                        | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE,
                PixelFormat.TRANSLUCENT);
        lp.gravity = Gravity.TOP | Gravity.START;
        windowManager.addView(overlayView, lp);

        // The render window above is not touchable. A transparent gate window
        // sized to the menu's touch rect forwards touches to the native UI and
        // lets everything else fall through to the game. This avoids the hidden
        // InternalInsetsInfo.touchableRegion field that is missing on Android 16.
        touchGate = new TouchGate(this);
        touchLp = new WindowManager.LayoutParams(
                1, 1,
                WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                        | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                        | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
                PixelFormat.TRANSLUCENT);
        touchLp.gravity = Gravity.TOP | Gravity.START;
        touchLp.x = -2; touchLp.y = -2;
        windowManager.addView(touchGate, touchLp);
        handler.post(touchSync);
    }

    @Override
    public void onDestroy() {
        handler.removeCallbacks(touchSync);
        LmNative.nativeStop();
        if (touchGate != null) {
            try { windowManager.removeView(touchGate); } catch (Throwable ignored) {}
            touchGate = null;
        }
        if (overlayView != null) {
            windowManager.removeView(overlayView);
            overlayView = null;
        }
        super.onDestroy();
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    // LmBridge callbacks — hook these up to your engine config store.
    @Override
    public void onToggle(String key, boolean enabled) {
        // Engine.setBool(key, enabled);
    }

    @Override
    public void onSlider(String key, int value) {
        // Engine.setInt(key, value);
    }

    @Override
    public void onRadio(String key, int index) {
        // Engine.setInt(key, index);
    }
}
