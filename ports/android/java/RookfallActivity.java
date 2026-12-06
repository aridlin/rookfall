package pl.aridlin.rookfall;

import android.app.NativeActivity;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.MediaStore;
import android.widget.Toast;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;

public final class RookfallActivity extends NativeActivity {
    private static final int EXPORT_PHOTO = 41, IMPORT_LINE_MUSIC = 42;
    private static final int LINE_MUSIC_LIMIT = 12 * 1024 * 1024;
    private File pending;

    public String serviceAddress() {
        String address = getIntent().getStringExtra("rookfall_server");
        return address == null ? "" : address;
    }

    public String servicePost(String address, String data) {
        java.net.HttpURLConnection connection = null;
        try {
            java.net.URL endpoint = new java.net.URL(address);
            if (!endpoint.getProtocol().equals("https")) return "";
            connection = (java.net.HttpURLConnection) endpoint.openConnection();
            connection.setInstanceFollowRedirects(false);
            connection.setConnectTimeout(3000);
            connection.setReadTimeout(4300);
            connection.setRequestMethod("POST");
            connection.setDoOutput(true);
            connection.setRequestProperty("Content-Type", "text/plain");
            byte[] body = data.getBytes(java.nio.charset.StandardCharsets.US_ASCII);
            connection.setFixedLengthStreamingMode(body.length);
            try (OutputStream out = connection.getOutputStream()) { out.write(body); }
            int code = connection.getResponseCode();
            if (code != 200) return code + "\n";
            try (InputStream input = connection.getInputStream();
                 java.io.ByteArrayOutputStream output = new java.io.ByteArrayOutputStream()) {
                byte[] buffer = new byte[8192];
                int count;
                while ((count = input.read(buffer)) != -1) {
                    if (output.size() + count > 150000) return "";
                    output.write(buffer, 0, count);
                }
                return code + "\n" + output.toString("US-ASCII");
            }
        } catch (IOException | RuntimeException error) {
            return "";
        } finally {
            if (connection != null) connection.disconnect();
        }
    }

    public String serviceClipboard(String value) {
        android.content.ClipboardManager clipboard = getSystemService(android.content.ClipboardManager.class);
        if (clipboard == null) return "";
        if (!value.isEmpty()) {
            clipboard.setPrimaryClip(android.content.ClipData.newPlainText("Rookfall recovery key", value));
            return "OK";
        }
        android.content.ClipData clip = clipboard.getPrimaryClip();
        if (clip == null || clip.getItemCount() == 0) return "";
        return clip.getItemAt(0).coerceToText(this).toString();
    }

    // Called on the native game thread after the shutter has rendered a clean frame.
    public synchronized int savePhoto(String name, byte[] png) {
        if (Build.VERSION.SDK_INT >= 29) {
            ContentResolver resolver = getContentResolver();
            ContentValues details = new ContentValues();
            details.put(MediaStore.Images.Media.DISPLAY_NAME, name);
            details.put(MediaStore.Images.Media.MIME_TYPE, "image/png");
            details.put(MediaStore.Images.Media.RELATIVE_PATH, "Pictures/Rookfall");
            details.put(MediaStore.Images.Media.IS_PENDING, 1);
            Uri item = null;
            try {
                item = resolver.insert(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, details);
                if (item == null) return 0;
                try (OutputStream out = resolver.openOutputStream(item)) {
                    if (out == null) throw new IOException("Unable to open image");
                    out.write(png);
                }
                details.clear();
                details.put(MediaStore.Images.Media.IS_PENDING, 0);
                if (resolver.update(item, details, null, null) != 1) throw new IOException("Unable to publish image");
                return 1;
            } catch (IOException | RuntimeException e) {
                if (item != null) {
                    try { resolver.delete(item, null, null); } catch (RuntimeException ignored) {}
                }
                return 0;
            }
        }

        // Android 8/9: the user selects a document without granting access to their library.
        if (pending != null) return 2;
        try {
            pending = File.createTempFile("selfie-", ".png", getCacheDir());
            try (FileOutputStream out = new FileOutputStream(pending)) { out.write(png); }
            Intent pick = new Intent(Intent.ACTION_CREATE_DOCUMENT)
                .addCategory(Intent.CATEGORY_OPENABLE).setType("image/png")
                .putExtra(Intent.EXTRA_TITLE, name);
            runOnUiThread(() -> {
                try { startActivityForResult(pick, EXPORT_PHOTO); }
                catch (RuntimeException e) { discardPending(); toast("Could not open the file picker"); }
            });
            return 2;
        } catch (IOException | RuntimeException e) {
            discardPending();
            return 0;
        }
    }

    public void importLineMusic() {
        Intent pick = new Intent(Intent.ACTION_OPEN_DOCUMENT)
            .addCategory(Intent.CATEGORY_OPENABLE).setType("audio/mpeg");
        runOnUiThread(() -> {
            try { startActivityForResult(pick, IMPORT_LINE_MUSIC); }
            catch (RuntimeException e) { toast("Could not open the file picker"); }
        });
    }

    private void saveLineMusic(Uri source) {
        File temporary = null;
        File track = new File(getFilesDir(), "adventurelinemusic.mp3");
        try {
            temporary = File.createTempFile("line-music-", ".mp3", getFilesDir());
            try (InputStream in = getContentResolver().openInputStream(source);
                 OutputStream out = new FileOutputStream(temporary)) {
                if (in == null) throw new IOException("Unable to read music");
                byte[] buffer = new byte[16384];
                int total = 0;
                for (int count; (count = in.read(buffer)) != -1;) {
                    total += count;
                    if (total > LINE_MUSIC_LIMIT) throw new IOException("Music file too large");
                    out.write(buffer, 0, count);
                }
                if (total == 0) throw new IOException("Empty music file");
            }
            Files.move(temporary.toPath(), track.toPath(),
                       StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
            toast("Line music saved");
        } catch (IOException | RuntimeException e) {
            toast("Could not import line music");
        } finally {
            if (temporary != null) temporary.delete();
        }
    }

    private synchronized void discardPending() {
        if (pending != null) pending.delete();
        pending = null;
    }
    private void toast(String text) { Toast.makeText(this, text, Toast.LENGTH_SHORT).show(); }
    @Override protected synchronized void onSaveInstanceState(Bundle state) {
        super.onSaveInstanceState(state);
        if (pending != null) state.putString("photo", pending.getName());
    }
    @Override protected void onCreate(Bundle state) {
        if (state != null && state.getString("photo") != null)
            pending = new File(getCacheDir(), state.getString("photo"));
        super.onCreate(state);
        if (state == null) RookfallUpdate.check(this);
    }
    @Override protected synchronized void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request == IMPORT_LINE_MUSIC) {
            if (result == RESULT_OK && data != null && data.getData() != null) saveLineMusic(data.getData());
            return;
        }
        if (request != EXPORT_PHOTO || pending == null) return;
        try {
            if (result != RESULT_OK || data == null || data.getData() == null) return;
            try (OutputStream out = getContentResolver().openOutputStream(data.getData())) {
                if (out == null) throw new IOException("Unable to open file");
                Files.copy(pending.toPath(), out);
            }
            toast("Selfie saved");
        } catch (IOException | RuntimeException e) {
            toast("Could not save selfie");
        } finally { discardPending(); }
    }
}
