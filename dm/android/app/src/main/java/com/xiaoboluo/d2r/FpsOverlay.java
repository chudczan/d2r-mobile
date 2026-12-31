package com.xiaoboluo.d2r;

import android.content.Context;
import android.graphics.Typeface;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.view.Gravity;
import android.view.View;
import android.view.WindowInsets;
import android.widget.FrameLayout;
import android.widget.TextView;
import java.util.Locale;

/** Noninteractive Android counterpart of Harmony's one-second FPS label. */
final class FpsOverlay extends TextView {
    private final Handler handler = new Handler(Looper.getMainLooper());
    private final FpsSample sample = new FpsSample();
    private boolean running;
    private final Runnable tick = new Runnable() {
        @Override public void run() {
            if (!running) return;
            long count = DmActivity.nativeFpsSnapshot();
            double fps = sample.update(count, SystemClock.elapsedRealtime());
            if (count < 0) setVisibility(View.GONE);
            else {
                setText(Double.isNaN(fps) ? "… FPS" : String.format(Locale.ROOT, "%.1f FPS", fps));
                setVisibility(View.VISIBLE);
            }
            handler.postDelayed(this, 1000);
        }
    };
    FpsOverlay(Context context) {
        super(context);
        setTextSize(18); setTypeface(Typeface.MONOSPACE, Typeface.BOLD);
        setTextColor(0xff66dd66); setBackgroundColor(0x99000000);
        setPadding(dp(8), dp(2), dp(8), dp(2)); setMaxLines(1);
        setClickable(false); setLongClickable(false); setFocusable(false);
        setVisibility(View.GONE);
        setOnApplyWindowInsetsListener((view, insets) -> {
            if (getLayoutParams() instanceof FrameLayout.LayoutParams) {
                FrameLayout.LayoutParams p = (FrameLayout.LayoutParams)getLayoutParams();
                p.topMargin = dp(8) + insets.getInsets(WindowInsets.Type.displayCutout()).top;
                setLayoutParams(p);
            }
            return insets;
        });
    }
    FrameLayout.LayoutParams layout() {
        FrameLayout.LayoutParams p = new FrameLayout.LayoutParams(-2, -2, Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        p.topMargin = dp(8); return p;
    }
    private int dp(int value) { return Math.round(value * getResources().getDisplayMetrics().density); }
    void start() { if (running) return; running = true; sample.reset(); handler.post(tick); }
    void stop() { running = false; handler.removeCallbacks(tick); sample.reset(); setVisibility(View.GONE); }
}
