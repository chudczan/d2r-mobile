package com.xiaoboluo.d2r;
public final class FpsSampleTest {
    private static void nan(double x) { if (!Double.isNaN(x)) throw new AssertionError("Expected a fresh baseline"); }
    private static void fps(double x, double expected) { if (Math.abs(x - expected) > 0.000001) throw new AssertionError(x + " != " + expected); }
    public static void main(String[] args) {
        FpsSample s = new FpsSample();
        nan(s.update(100, 0)); fps(s.update(116, 1000), 16);
        fps(s.update(140, 2500), 16); // delayed UI timer uses elapsed 1.5 s, not assumed 1 s
        fps(s.update(179, 5000), 15.6); fps(s.update(179, 6000), 0);
        nan(s.update(-1, 7000)); nan(s.update(300, 10000)); fps(s.update(316, 11000), 16);
        nan(s.update(5, 12000)); fps(s.update(21, 13000), 16); // counter reset
        nan(s.update(30, 13000)); nan(s.update(31, 12000)); fps(s.update(47, 13000), 16);
        s.reset(); nan(s.update(2000, 100000)); fps(s.update(2030, 102000), 15); // pause/resume baseline
        System.out.println("PASS FPS sampling, delayed timer, hidden/re-enabled HUD, counter and clock resets, pause/resume");
    }
}
