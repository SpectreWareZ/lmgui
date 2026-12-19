package com.lm.gui;

import android.app.Activity;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.os.Bundle;
import android.util.Log;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.TextView;

import java.io.IOException;
import java.io.InputStream;

/** Opens straight into the LM GUI panel, fullscreen landscape, no permission prompts. */
public final class MainActivity extends Activity implements LmBridge {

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

    private final class PanelView extends SurfaceView implements SurfaceHolder.Callback {
        PanelView(Context context) {
            super(context);
            setZOrderOnTop(true);
            getHolder().setFormat(PixelFormat.TRANSLUCENT);
            getHolder().addCallback(this);
        }

        @Override
        public void surfaceCreated(SurfaceHolder holder) {
            try {
                Diag.d("surfaceCreated:enter");
                LmNative.nativeSetBridge(MainActivity.this);
                int fd = Diag.openCrashFd(getApplicationContext());
                Diag.d("surfaceCreated:crash_fd=" + fd);
                LmNative.nativeSetDiagFd(fd);
                boolean started = LmNative.nativeStart(holder.getSurface(),
                        getResources().getDisplayMetrics().density);
                Diag.d("surfaceCreated:nativeStart=" + started);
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
                    } catch (IOException e) {
                        Log.e("LMGUI", "asset fail " + name, e);
                    }
                }
            } catch (Throwable t) {
                Diag.d("surfaceCreated:FATAL " + Log.getStackTraceString(t));
                Log.e("LMGUI", "surfaceCreated failed", t);
            }
        }

        @Override
        public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {}

        @Override
        public void surfaceDestroyed(SurfaceHolder holder) {
            Diag.d("surfaceDestroyed");
            try { LmNative.nativeStop(); } catch (Throwable ignored) {}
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

    private PanelView panelView;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        Diag.init(getApplicationContext());
        Diag.installUncaughtHandler();
        Diag.d("MainActivity onCreate");
        super.onCreate(savedInstanceState);
        try {
            requestWindowFeature(Window.FEATURE_NO_TITLE);
            getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN,
                    WindowManager.LayoutParams.FLAG_FULLSCREEN);
            getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            panelView = new PanelView(this);
            panelView.setBackgroundColor(0xFF070B14);
            setContentView(panelView);
            Diag.d("MainActivity content set");
            hideSystemBars();
        } catch (Throwable t) {
            Diag.d("MainActivity onCreate FATAL " + Log.getStackTraceString(t));
            TextView tv = new TextView(this);
            tv.setText("LM GUI failed to start:\n\n" + Log.getStackTraceString(t));
            tv.setTextColor(Color.WHITE);
            tv.setBackgroundColor(Color.BLACK);
            tv.setPadding(32, 32, 32, 32);
            tv.setGravity(Gravity.CENTER);
            setContentView(tv);
        }
    }

    private void hideSystemBars() {
        View decor = getWindow().getDecorView();
        decor.setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                        | View.SYSTEM_UI_FLAG_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                        | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) hideSystemBars();
    }

    @Override
    protected void onDestroy() {
        if (panelView != null) {
            try { LmNative.nativeStop(); } catch (Throwable ignored) {}
        }
        super.onDestroy();
    }

    @Override
    public void onToggle(String key, boolean enabled) {
        Diag.d("toggle " + key + "=" + enabled);
    }

    @Override
    public void onSlider(String key, int value) {
        Diag.d("slider " + key + "=" + value);
    }

    @Override
    public void onRadio(String key, int index) {
        Diag.d("radio " + key + "=" + index);
    }
}
