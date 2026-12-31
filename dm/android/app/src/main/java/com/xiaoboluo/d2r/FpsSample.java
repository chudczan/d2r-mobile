package com.xiaoboluo.d2r;

/** Average presentation throughput over the real monotonic sampling interval. */
final class FpsSample {
    private long frames = -1, at;
    void reset() { frames = -1; at = 0; }
    double update(long count, long nowMillis) {
        if (count < 0) { reset(); return Double.NaN; }
        if (frames < 0 || count < frames || nowMillis <= at) {
            frames = count; at = nowMillis; return Double.NaN;
        }
        double fps = (count - frames) * 1000.0 / (nowMillis - at);
        frames = count; at = nowMillis;
        return fps;
    }
}
