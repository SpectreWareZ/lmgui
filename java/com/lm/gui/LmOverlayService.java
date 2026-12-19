package com.lm.gui;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.PixelFormat;
import android.os.Build;
import android.os.IBinder;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.ViewTreeObserver;
import android.view.WindowManager;

import java.io.IOException;
import java.io.InputStream;

public final class LmOverlayService extends Service implements LmBridge {

    private static final String CHANNEL_ID = "lm_gui_overlay";
    private static final int NOTIFY_ID = 4201;

    private static final String[] ASSETS = {
        "logo.png",
        "header_bg.png",
        "card_bg.png",
        "notice_bg.png",
        "icon_aim.png",
        "icon_esp.png",
        "icon_mem.png",
        "icon_set.png",
        "icon_target.png",
        "icon_crosshair.png",
        "icon_eye.png",
        "icon_hud.png",
        "icon_lock.png",
        "icon_info.png",
        "icon_radar.png",
        "icon_shield.png",
        "icon_health.png",
        "icon_speed.png",
        "icon_box.png",
        "icon_line.png",
        "icon_dist.png",
        "icon_skull.png"
    };

    private WindowManager windowManager;
    private OverlayView overlayView;
    private final int[] touchRect = new int[4];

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
            LmNative.nativeStart(holder.getSurface(), getResources().getDisplayMetrics().density);
            for (String name : ASSETS) {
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
            Notification n = new Notification.Builder(this, CHANNEL_ID)
                    .setContentTitle("LM GUI")
                    .setContentText("Panel is running")
                    .setSmallIcon(android.R.drawable.ic_menu_view)
                    .build();
            startForeground(NOTIFY_ID, n);
        }
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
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
                        | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
                PixelFormat.TRANSLUCENT);
        lp.gravity = Gravity.TOP | Gravity.START;
        windowManager.addView(overlayView, lp);

        // Full-screen overlay only intercepts touches inside the menu panel (or
        // the floating logo when hidden); everything else falls through to the game.
        overlayView.getViewTreeObserver().addOnComputeInternalInsetsListener(
                new ViewTreeObserver.OnComputeInternalInsetsListener() {
                    @Override
                    public void onComputeInternalInsets(ViewTreeObserver.InternalInsetsInfo info) {
                        info.setTouchableInsets(
                                ViewTreeObserver.InternalInsetsInfo.TOUCHABLE_INSETS_REGION);
                        if (LmNative.nativeGetTouchRect(touchRect)
                                && touchRect[2] > touchRect[0] && touchRect[3] > touchRect[1]) {
                            info.touchableRegion.set(touchRect[0], touchRect[1],
                                    touchRect[2], touchRect[3]);
                        } else {
                            info.touchableRegion.setEmpty();
                        }
                    }
                });
    }

    @Override
    public void onDestroy() {
        LmNative.nativeStop();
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
