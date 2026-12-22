package pl.aridlin.rookfall;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.KeyFactory;
import java.security.Signature;
import java.security.spec.X509EncodedKeySpec;

// No Android dependencies. Check both sources in the same way as the desktop client.
final class UpdateFeed {
    static final String PRIMARY = "https://aridlin.pl/rookfall/";
    static final String MIRROR = "https://github.com/aridlin/rookfall/releases/";
    static final String APK = "/Rookfall-Android.apk";
    private static final String VERSION = "[0-9]{1,4}(\\.[0-9]{1,4}){2}";
    final String version;
    final String revision;
    final boolean mirror;

    private UpdateFeed(String version, String revision, boolean mirror) {
        this.version = version;
        this.revision = revision;
        this.mirror = mirror;
    }

    private static HttpURLConnection open(String url, boolean mirror, String method) throws IOException {
        URL target = new URL(url);
        for (int hop = 0; hop <= 4; ++hop) {
            HttpURLConnection connection = (HttpURLConnection) target.openConnection();
            connection.setInstanceFollowRedirects(false);
            connection.setConnectTimeout(5000);
            connection.setReadTimeout(5000);
            connection.setUseCaches(false);
            connection.setRequestMethod(method);
            connection.setRequestProperty("Cache-Control", "no-cache");
            try {
                int status = connection.getResponseCode();
                if (status == 200) return connection;
                String location = connection.getHeaderField("Location");
                if (!mirror || status < 300 || status >= 400 || location == null)
                    throw new IOException("Update host returned " + status);
                target = new URL(target, location);
                if (!target.getProtocol().equals("https") ||
                    !(target.getHost().equals("github.com") || target.getHost().endsWith(".githubusercontent.com")))
                    throw new IOException("Invalid release redirect");
            } catch (IOException e) {
                connection.disconnect();
                throw e;
            }
            connection.disconnect();
        }
        throw new IOException("Too many release redirects");
    }

    static UpdateFeed parse(byte[] envelope, byte[] key, boolean mirror) throws Exception {
        int signedSize = envelope.length - 384;
        if (signedSize <= 0 || envelope.length > 4096) return null;
        Signature verifier = Signature.getInstance("SHA256withRSA");
        verifier.initVerify(KeyFactory.getInstance("RSA").generatePublic(new X509EncodedKeySpec(key)));
        verifier.update(envelope, 0, signedSize);
        if (!verifier.verify(envelope, signedSize, 384)) return null;
        String[] parts = new String(envelope, 0, signedSize, StandardCharsets.US_ASCII).split("\\s+");
        if (parts.length < 6 || !parts[0].equals("ROOKFALL-UPDATE-1") ||
            !parts[1].matches(VERSION) || !parts[2].matches("native-[0-9a-f]{12}")) return null;
        for (int i = 3; i + 2 < parts.length; i += 3) {
            if (!parts[i].equals("Rookfall-Android.apk")) continue;
            int size = Integer.parseInt(parts[i+1]);
            if (size > 0 && size <= 32*1024*1024 && parts[i+2].matches("[0-9a-f]{64}"))
                return new UpdateFeed(parts[1], parts[2], mirror);
        }
        return null;
    }

    private static UpdateFeed read(byte[] key, boolean mirror) {
        String url = (mirror ? MIRROR + "latest/download/" : PRIMARY) + "update-v1.bin";
        try {
            HttpURLConnection connection = open(url, mirror, "GET");
            try (InputStream in = connection.getInputStream()) {
                ByteArrayOutputStream data = new ByteArrayOutputStream();
                byte[] buffer = new byte[1024];
                for (int count; (count = in.read(buffer)) != -1;) {
                    if (data.size() + count > 4096) return null;
                    data.write(buffer, 0, count);
                }
                return parse(data.toByteArray(), key, mirror);
            } finally {
                connection.disconnect();
            }
        } catch (Exception unavailable) {
            return null;
        }
    }

    static UpdateFeed latest(byte[] key) {
        UpdateFeed first = read(key, false);
        UpdateFeed second = read(key, true);
        return first == null || (second != null && second.newerThan(first.version)) ? second : first;
    }

    String downloadURL() {
        String origin = PRIMARY + revision + APK;
        String github = MIRROR + "download/v" + version + APK;
        String preferred = mirror ? github : origin;
        try {
            open(preferred, mirror, "HEAD").disconnect();
            return preferred;
        } catch (IOException unavailable) {
            return mirror ? origin : github;
        }
    }

    boolean newerThan(String installed) {
        if (installed == null || !installed.matches(VERSION)) return false;
        String[] a = version.split("\\."), b = installed.split("\\.");
        for (int i = 0; i < 3; i++) {
            int left = Integer.parseInt(a[i]), right = Integer.parseInt(b[i]);
            if (left != right) return left > right;
        }
        return false;
    }
}
