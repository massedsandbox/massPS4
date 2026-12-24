import java.nio.file.*;
import java.nio.charset.StandardCharsets;
public class Validate {
    public static void main(String[] args) throws Exception {
        if (args.length != 1) throw new IllegalArgumentException("Expected HTML path");
        String html = Files.readString(Path.of(args[0]), StandardCharsets.UTF_8);
        for (String token : new String[]{"massPS4Profile", "massPS4", "requestAnimationFrame", "F11", "getGamepads", "Welcome back"}) {
            if (!html.contains(token)) throw new IllegalStateException("Missing UI feature: " + token);
        }
        System.out.println("Offline UI package validated.");
    }
}
