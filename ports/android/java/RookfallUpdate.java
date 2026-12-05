package pl.aridlin.rookfall;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.util.Base64;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.KeyFactory;
import java.security.Signature;
import java.security.spec.X509EncodedKeySpec;

final class RookfallUpdate {
    private static final String HOST = "https://aridlin.pl/rookfall/";
    private static final String PUBLIC_KEY = "MIIBojANBgkqhkiG9w0BAQEFAAOCAY8AMIIBigKCAYEAzei+QrlGKGp6+aDACXWK43qTIFd9CROa62vtgsnoQCD5CqYGCOiDx0lJuhaNulxMfb+h7gXpZZX50kXDFx8kCDHQ8aCvZQCgmCquMt5+ypblYHfBUOMIslwwqAep2DS/wn4lk4uwczrh99puNRQ2TzbEd41b6hCLXm8SqFFSyr+27I8nIz6D8vUlZbtdDqZ2vIvMrSIoSr78Tk8FXfarTLezRfmGvYimfrFaRIGXx0n18Zb4ua+2zlgwbYPaFO3Q5LS98nrFDgvm7gdx61GZkZHGGagvT6WglKUQp5B6F0+6yjpyKsDeDF6MngAcCv9TlzF592IuQLxMDHGDo2MQnqj1VaYvLai/feoqgmAdlxTZ+sB43l4DusIDpQI2MeFqWxmVTjnFqB4Fqy2P3TuUEoMFPXfKQzpjuW95UUGmpJqkLWT3HfhOSvElVJbslbu43pnMY0pAFrUwQCWz+5tC55kHz6K7OcM80M4bZzEO7xVucd2ynC4c76wijHs5PHAVAgMBAAE=";

    static void check(Activity activity) {
        new Thread(() -> {
            try {
                String installed = activity.getPackageManager()
                    .getPackageInfo(activity.getPackageName(), 0).versionName;
                String[] release = latest();
                if (release == null || !newer(release[1], installed)) return;
                String url = HOST + release[2] + "/Rookfall-Android.apk";
                activity.runOnUiThread(() -> {
                    if (activity.isFinishing() || activity.isDestroyed()) return;
                    new AlertDialog.Builder(activity)
                        .setTitle("Rookfall " + release[1])
                        .setNegativeButton("Later", null)
                        .setPositiveButton("Download update", (dialog, which) -> {
                            try { activity.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(url))); }
                            catch (RuntimeException ignored) {}
                        })
                        .show();
                });
            } catch (Exception ignored) {
                // A failed check leaves the installed game available offline.
            }
        }, "Rookfall update").start();
    }

    private static String[] latest() throws Exception {
        HttpURLConnection connection = (HttpURLConnection) new URL(HOST + "update-v1.bin").openConnection();
        connection.setInstanceFollowRedirects(false);
        connection.setConnectTimeout(5000);
        connection.setReadTimeout(5000);
        connection.setRequestProperty("Cache-Control", "no-cache");
        byte[] envelope;
        try {
            if (connection.getResponseCode() != 200) return null;
            try (InputStream in = connection.getInputStream()) {
                ByteArrayOutputStream data = new ByteArrayOutputStream();
                byte[] buffer = new byte[1024];
                for (int count; (count = in.read(buffer)) != -1;) {
                    if (data.size() + count > 4096) return null;
                    data.write(buffer, 0, count);
                }
                envelope = data.toByteArray();
            }
        } finally {
            connection.disconnect();
        }
        int signedSize = envelope.length - 384;
        if (signedSize <= 0) return null;
        Signature verifier = Signature.getInstance("SHA256withRSA");
        verifier.initVerify(KeyFactory.getInstance("RSA").generatePublic(
            new X509EncodedKeySpec(Base64.decode(PUBLIC_KEY, Base64.DEFAULT))));
        verifier.update(envelope, 0, signedSize);
        if (!verifier.verify(envelope, signedSize, 384)) return null;
        String[] parts = new String(envelope, 0, signedSize, StandardCharsets.US_ASCII).split("\\s+");
        if (parts.length < 6 || !parts[0].equals("ROOKFALL-UPDATE-1") ||
            !parts[2].matches("native-[0-9a-f]{12}")) return null;
        for (int i = 3; i + 2 < parts.length; i += 3)
            if (parts[i].equals("Rookfall-Android.apk") && parts[i + 2].matches("[0-9a-f]{64}")) return parts;
        return null;
    }

    private static boolean newer(String next, String installed) {
        if (installed == null || !next.matches("[0-9]{1,4}(\\.[0-9]{1,4}){2}")) return false;
        String[] a = next.split("\\."), b = installed.split("\\.");
        if (b.length != 3) return false;
        for (int i = 0; i < 3; i++) {
            int left = Integer.parseInt(a[i]), right = Integer.parseInt(b[i]);
            if (left != right) return left > right;
        }
        return false;
    }
}
