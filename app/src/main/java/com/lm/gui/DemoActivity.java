package com.lm.gui;

import android.app.Activity;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.TextView;

/** A simple dark screen so the overlay panel can be tested over another app. */
public final class DemoActivity extends Activity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(0xFF070B14);

        TextView tv = new TextView(this);
        tv.setText("DEMO TARGET APP\n\nmove around, the LM panel stays on top");
        tv.setTextColor(0xFF8BA4B5);
        tv.setTextSize(18);
        tv.setGravity(Gravity.CENTER);
        root.addView(tv, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT,
                FrameLayout.LayoutParams.MATCH_PARENT));

        View cube = new View(this);
        cube.setBackgroundColor(0xFF00E5FF);
        FrameLayout.LayoutParams cp = new FrameLayout.LayoutParams(120, 120);
        cp.gravity = Gravity.CENTER;
        root.addView(cube, cp);

        setContentView(root);
    }
}
