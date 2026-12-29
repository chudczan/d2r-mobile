package com.xiaoboluo.d2r;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.system.Os;
import org.json.JSONObject;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Enumeration;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

/** Driver selection happens before any Vulkan call, once per process. */
final class DriverSetup {
    static final int PICK_ZIP = 741;
    private static final long LIMIT = 256L * 1024 * 1024;
    private final Activity activity;
    private final Runnable resume;
    private boolean accepted, showing, busy;
    private File directory;
    private String name, library;

    DriverSetup(Activity activity, Runnable resume) {
        this.activity = activity; this.resume = resume;
        directory = new File(activity.getFilesDir(), "gpu-driver");
        readInstalled();
    }
    private boolean polish() { return java.util.Locale.getDefault().getLanguage().equals("pl"); }
    private String text(String pl, String en) { return polish() ? pl : en; }
    private void readInstalled() {
        name = library = null;
        try {
            JSONObject meta = new JSONObject(new String(Files.readAllBytes(new File(directory, "meta.json").toPath()), StandardCharsets.UTF_8));
            String lib = meta.getString("libraryName");
            if (safeLibrary(lib) && new File(directory, lib).isFile()) {
                library = lib; name = meta.optString("name", lib);
            }
        } catch (Exception ignored) { }
    }
    boolean ready() {
        if (accepted) return true;
        if (showing || busy) return false;
        showing = true;
        String system = text("Sterownik systemowy", "System driver");
        String[] choices = name == null ? new String[]{system, text("Wczytaj sterownik z ZIP…", "Import driver ZIP…")}
            : new String[]{system, name, text("Wczytaj inny sterownik z ZIP…", "Import another driver ZIP…")};
        new AlertDialog.Builder(activity)
            .setTitle(text("D2R — wybierz sterownik", "D2R — choose a driver"))
            .setItems(choices, (dialog, which) -> {
                showing = false;
                if (which == choices.length - 1) {
                    Intent pick = new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("*/*");
                    pick.addCategory(Intent.CATEGORY_OPENABLE);
                    activity.startActivityForResult(pick, PICK_ZIP);
                } else {
                    try {
                        Os.setenv("DM_NATIVE_LIB_DIR", activity.getApplicationInfo().nativeLibraryDir, true);
                        Os.setenv("DM_DRIVER_DIRECTORY", which == 0 ? "" : directory.getAbsolutePath(), true);
                        Os.setenv("DM_DRIVER_LIBRARY", which == 0 ? "" : library, true);
                        android.util.Log.i("dm", "Selected driver: " + (which == 0 ? system : name));
                        chooseGraphicsProfile();
                    } catch (Exception error) { failure(error); }
                }
            })
            .setNegativeButton(text("Zamknij", "Close"), (d, w) -> activity.finish())
            .setOnCancelListener(d -> { showing = false; activity.finish(); })
            .show();
        return false;
    }
    private void chooseGraphicsProfile() {
        showing = true;
        String[] labels = {
            text("Wydajność — 540p, skala 3D 60%", "Performance — 540p, 3D scale 60%"),
            text("Zrównoważony — 720p, skala 3D 75%", "Balanced — 720p, 3D scale 75%"),
            text("Jakość — 1080p, skala 3D 100%", "Quality — 1080p, 3D scale 100%")
        };
        int previous = activity.getPreferences(0).getInt("graphicsProfile", 0);
        if (previous < 0 || previous >= labels.length) previous = 0;
        new AlertDialog.Builder(activity)
            .setTitle(text("Profil grafiki", "Graphics profile"))
            .setSingleChoiceItems(labels, previous, (d, w) -> { })
            .setPositiveButton(text("Uruchom", "Start"), (dialog, which) -> {
                int profile = ((AlertDialog)dialog).getListView().getCheckedItemPosition();
                String[] resolution = {"540", "720", "1080"};
                String[] scale = {"0.60", "0.75", "1.00"};
                if (profile < 0 || profile >= resolution.length) profile = 0;
                try {
                    // Set before loading libdm and before its first nativeSurface:
                    // the first surface fixes the startup texture-size cap.
                    Os.setenv("DM_ANDROID_RES", resolution[profile], true);
                    Os.setenv("DM_3D_SCALE", scale[profile], true);
                    activity.getPreferences(0).edit().putInt("graphicsProfile", profile).apply();
                    android.util.Log.i("dm", "Graphics profile: short side=" + resolution[profile] + " 3D=" + scale[profile]);
                    showing = false; accepted = true; resume.run();
                } catch (Exception error) { showing = false; failure(error); }
            })
            .setNegativeButton(text("Wstecz", "Back"), (d, w) -> { showing = false; ready(); })
            .setOnCancelListener(d -> { showing = false; ready(); })
            .show();
    }

    void picked(Uri uri) {
        if (uri == null) { ready(); return; }
        busy = true;
        AlertDialog progress = new AlertDialog.Builder(activity)
            .setMessage(text("Importowanie sterownika…", "Importing driver…")).setCancelable(false).create();
        progress.show();
        new Thread(() -> {
            Exception failure = null;
            try { install(uri); } catch (Exception e) { failure = e; }
            Exception error = failure;
            activity.runOnUiThread(() -> {
                busy = false; progress.dismiss();
                if (error == null) { readInstalled(); ready(); } else failure(error);
            });
        }, "driver-import").start();
    }
    private void failure(Exception error) {
        showing = true;
        new AlertDialog.Builder(activity).setTitle(text("Nie udało się wczytać sterownika", "Driver import failed"))
            .setMessage(error.getMessage()).setPositiveButton("OK", (d, w) -> { showing = false; ready(); }).show();
    }
    private static boolean safeLibrary(String s) {
        return s != null && s.matches("[A-Za-z0-9_-][A-Za-z0-9._-]*\\.so");
    }
    private static long copy(InputStream in, OutputStream out, long limit) throws IOException {
        byte[] buffer = new byte[65536]; long count = 0;
        for (int n; (n = in.read(buffer)) != -1;) {
            count += n; if (count > limit) throw new IOException("Driver package is too large");
            out.write(buffer, 0, n);
        }
        return count;
    }
    private void install(Uri uri) throws Exception {
        File zip = new File(activity.getCacheDir(), "driver-import.zip");
        File stage = new File(activity.getFilesDir(), "gpu-driver-staging");
        File backup = new File(activity.getFilesDir(), "gpu-driver-backup");
        remove(stage); if (!stage.mkdirs()) throw new IOException("Cannot create driver directory");
        try {
            try (InputStream in = activity.getContentResolver().openInputStream(uri);
                 OutputStream out = new FileOutputStream(zip)) {
                if (in == null) throw new IOException("Cannot open ZIP"); copy(in, out, LIMIT);
            }
            try (ZipFile archive = new ZipFile(zip)) {
                ZipEntry entry = archive.getEntry("meta.json");
                if (entry == null) throw new IOException("ZIP must contain meta.json at its root");
                ByteArrayOutputStream data = new ByteArrayOutputStream();
                try (InputStream in = archive.getInputStream(entry)) { copy(in, data, 65536); }
                JSONObject meta = new JSONObject(data.toString(StandardCharsets.UTF_8.name()));
                String lib = meta.getString("libraryName");
                if (meta.optInt("schemaVersion", 0) != 1 || !safeLibrary(lib)) throw new IOException("Unsupported driver metadata");
                if (meta.optInt("minApi", 0) > Build.VERSION.SDK_INT) throw new IOException("Driver requires a newer Android version");
                long total = 0; java.util.HashSet<String> seen = new java.util.HashSet<>();
                Enumeration<? extends ZipEntry> entries = archive.entries();
                while (entries.hasMoreElements()) {
                    ZipEntry item = entries.nextElement(); String filename = item.getName();
                    if (item.isDirectory() || !filename.endsWith(".so")) continue;
                    if (!safeLibrary(filename) || !seen.add(filename)) throw new IOException("Invalid or duplicate library path");
                    File output = new File(stage, filename);
                    try (InputStream in = archive.getInputStream(item); OutputStream out = new FileOutputStream(output)) {
                        total += copy(in, out, LIMIT - total);
                    }
                    byte[] elf = new byte[20];
                    try (DataInputStream in = new DataInputStream(new FileInputStream(output))) { in.readFully(elf); }
                    if (elf[0] != 0x7f || elf[1] != 'E' || elf[2] != 'L' || elf[3] != 'F' || elf[4] != 2 || elf[5] != 1
                        || elf[16] != 3 || elf[17] != 0 || (elf[18] & 255) != 183 || elf[19] != 0)
                        throw new IOException("Driver must be an Android ARM64 shared library");
                    if (!output.setReadOnly()) throw new IOException("Cannot protect imported driver");
                }
                if (!new File(stage, lib).isFile()) throw new IOException("Driver library is missing");
                Files.write(new File(stage, "meta.json").toPath(), meta.toString().getBytes(StandardCharsets.UTF_8));
            }
            // Preserve a working import until the replacement is fully validated.
            remove(backup);
            if (directory.exists() && !directory.renameTo(backup)) throw new IOException("Cannot back up current driver");
            if (!stage.renameTo(directory)) {
                backup.renameTo(directory); throw new IOException("Cannot activate driver");
            }
            remove(backup);
        } finally { zip.delete(); remove(stage); }
    }
    private static void remove(File file) throws IOException {
        File[] children = file.listFiles();
        if (children != null) for (File child : children) remove(child);
        if (file.exists() && !file.delete()) throw new IOException("Cannot remove " + file.getName());
    }
}
