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
import android.view.Window;
import android.view.WindowManager;
import android.widget.TextView;

import java.io.IOException;
import java.io.InputStream;

/** Diagnostic test host for the LM GUI panel. */
public final class LmTestActivity extends Activity implements LmBridge {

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
            Diag.d("panel:ctor");
            setZOrderOnTop(true);
            getHolder().setFormat(PixelFormat.TRANSLUCENT);
            getHolder().addCallback(this);
        }

        @Override
        public void surfaceCreated(SurfaceHolder holder) {
            Diag.d("surfaceCreated:enter");
            try {
                LmNative.nativeSetBridge(LmTestActivity.this);
                Diag.d("surfaceCreated:bridge_set");
                int crashFd = Diag.openCrashFd(getApplicationContext());
                LmNative.nativeSetDiagFd(crashFd);
                Diag.d("surfaceCreated:diag_fd=" + crashFd);
                boolean started = LmNative.nativeStart(holder.getSurface(),
                        getResources().getDisplayMetrics().density);
                Diag.d("surfaceCreated:nativeStart=" + started);
                int loaded = 0;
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
                            loaded++;
                        }
                    } catch (IOException e) {
                        Diag.d("asset fail " + name + " " + e);
                    }
                }
                Diag.d("surfaceCreated:assets_loaded=" + loaded);
            } catch (Throwable t) {
                Diag.d("surfaceCreated:FATAL " + Log.getStackTraceString(t));
                throw t;
            }
        }

        @Override
        public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
            Diag.d("surfaceChanged " + width + "x" + height);
        }

        @Override
        public void surfaceDestroyed(SurfaceHolder holder) {
            Diag.d("surfaceDestroyed:enter");
            try { LmNative.nativeStop(); } catch (Throwable t) { Diag.d("nativeStop " + t); }
            Diag.d("surfaceDestroyed:done");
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
        Diag.d("=== LmTestActivity onCreate ===");
        super.onCreate(savedInstanceState);
        Diag.d("onCreate:super done");
        try {
            requestWindowFeature(Window.FEATURE_NO_TITLE);
            getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN,
                    WindowManager.LayoutParams.FLAG_FULLSCREEN);
            panelView = new PanelView(this);
            panelView.setBackgroundColor(0xFF070B14);
            setContentView(panelView);
            Diag.d("onCreate:content set");
        } catch (Throwable t) {
            Diag.d("onCreate:FATAL " + Log.getStackTraceString(t));
            TextView tv = new TextView(this);
            tv.setText("LM GUI failed to start:\n\n" + Log.getStackTraceString(t));
            tv.setTextColor(Color.WHITE);
            tv.setBackgroundColor(Color.BLACK);
            tv.setPadding(32, 32, 32, 32);
            tv.setGravity(Gravity.CENTER);
            setContentView(tv);
        }
    }

    @Override
    protected void onDestroy() {
        Diag.d("onDestroy");
        if (panelView != null) {
            try { LmNative.nativeStop(); } catch (Throwable t) { Diag.d("onDestroy stop " + t); }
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
