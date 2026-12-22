package pl.aridlin.rookfall;

// javac --release 8 -d /tmp/check ports/android/java/UpdateFeed.java tools/VerifyUpdateFeed.java
// java -cp /tmp/check pl.aridlin.rookfall.VerifyUpdateFeed path/to/update-v1.bin [--live]
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.Base64;

public class VerifyUpdateFeed {
    public static void main(String[] args) throws Exception {
        byte[] key = Base64.getMimeDecoder().decode(String.join("", Files.readAllLines(
            Paths.get("tools/update-public.pem"))).replace("-----BEGIN PUBLIC KEY-----", "")
            .replace("-----END PUBLIC KEY-----", ""));
        byte[] data = Files.readAllBytes(Paths.get(args[0]));
        UpdateFeed valid = UpdateFeed.parse(data, key, false);
        if (valid == null || !valid.newerThan("0.0.0") || valid.newerThan(valid.version)
                || valid.newerThan("9999.0.0")) throw new AssertionError("Version selection");
        data[0] ^= 1;
        if (UpdateFeed.parse(data, key, true) != null) throw new AssertionError("Invalid manifest");
        if (args.length == 2 && args[1].equals("--live")) {
            UpdateFeed actual = UpdateFeed.latest(key);
            if (actual == null || !actual.version.equals(valid.version) || !actual.revision.equals(valid.revision))
                throw new AssertionError("Wrong published version");
            System.out.println("Live Android offer " + actual.version + " at " + actual.downloadURL());
        }
        System.out.println("Android signature and version checks passed");
    }
}
