package pl.aridlin.rookfall;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.util.Base64;

final class RookfallUpdate {
    private static final String PUBLIC_KEY = "MIIBojANBgkqhkiG9w0BAQEFAAOCAY8AMIIBigKCAYEAzei+QrlGKGp6+aDACXWK43qTIFd9CROa62vtgsnoQCD5CqYGCOiDx0lJuhaNulxMfb+h7gXpZZX50kXDFx8kCDHQ8aCvZQCgmCquMt5+ypblYHfBUOMIslwwqAep2DS/wn4lk4uwczrh99puNRQ2TzbEd41b6hCLXm8SqFFSyr+27I8nIz6D8vUlZbtdDqZ2vIvMrSIoSr78Tk8FXfarTLezRfmGvYimfrFaRIGXx0n18Zb4ua+2zlgwbYPaFO3Q5LS98nrFDgvm7gdx61GZkZHGGagvT6WglKUQp5B6F0+6yjpyKsDeDF6MngAcCv9TlzF592IuQLxMDHGDo2MQnqj1VaYvLai/feoqgmAdlxTZ+sB43l4DusIDpQI2MeFqWxmVTjnFqB4Fqy2P3TuUEoMFPXfKQzpjuW95UUGmpJqkLWT3HfhOSvElVJbslbu43pnMY0pAFrUwQCWz+5tC55kHz6K7OcM80M4bZzEO7xVucd2ynC4c76wijHs5PHAVAgMBAAE=";

    static void check(Activity activity) {
        new Thread(() -> {
            try {
                String installed = activity.getPackageManager()
                    .getPackageInfo(activity.getPackageName(), 0).versionName;
                byte[] key = Base64.decode(PUBLIC_KEY, Base64.DEFAULT);
                UpdateFeed offer = UpdateFeed.latest(key);
                if (offer == null) {
                    Thread.sleep(15000);
                    if (activity.isFinishing() || activity.isDestroyed()) return;
                    offer = UpdateFeed.latest(key);
                }
                if (offer == null || !offer.newerThan(installed)) return;
                String version = offer.version;
                String url = offer.downloadURL();
                activity.runOnUiThread(() -> {
                    if (activity.isFinishing() || activity.isDestroyed()) return;
                    new AlertDialog.Builder(activity)
                        .setTitle("Rookfall " + version)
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

}
