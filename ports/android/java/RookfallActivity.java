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
import java.io.OutputStream;
import java.nio.file.Files;

public final class RookfallActivity extends NativeActivity {
    private static final int EXPORT_PHOTO = 41;
    private File pending;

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
