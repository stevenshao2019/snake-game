import com.googlecode.lanterna.SGR;
import com.googlecode.lanterna.TerminalSize;
import com.googlecode.lanterna.input.KeyStroke;
import com.googlecode.lanterna.input.KeyType;
import com.googlecode.lanterna.screen.Screen;
import com.googlecode.lanterna.screen.TerminalScreen;
import com.googlecode.lanterna.terminal.DefaultTerminalFactory;
import com.googlecode.lanterna.terminal.Terminal;

import java.io.IOException;
import java.util.Random;

/**
 * Terminal-based Snake game using lanterna (Java equivalent of ncurses).
 *
 * Compile:  javac -cp lanterna-3.x.jar Snake.java
 * Run:      java -cp .:lanterna-3.x.jar Snake
 */
public class Snake {

    record Point(int y, int x) {}

    private static final Point UP    = new Point(-1,  0);
    private static final Point DOWN  = new Point( 1,  0);
    private static final Point LEFT  = new Point( 0, -1);
    private static final Point RIGHT = new Point( 0,  1);
    private static final int MAX_BODY = 4096;

    private static boolean eq(Point a, Point b) {
        return a.y == b.y && a.x == b.x;
    }

    private static boolean opposite(Point a, Point b) {
        return a.y + b.y == 0 && a.x + b.x == 0;
    }

    // ────────────────────────────── main ───────────────────────────────────

    public static void main(String[] args) throws IOException {
        DefaultTerminalFactory factory = new DefaultTerminalFactory();
        Terminal terminal = factory.createTerminal();
        Screen screen = new TerminalScreen(terminal);
        screen.startScreen();
        try {
            terminal.setCursorVisible(false);
            Random rand = new Random();
            while (true) {
                if (!showMenu(screen)) break;
                gameLoop(screen, rand);
                screen.clear();
                screen.refresh();
            }
        } finally {
            screen.stopScreen();
            terminal.close();
        }
    }

    // ────────────────────────────── menu ───────────────────────────────────

    private static boolean showMenu(Screen screen) throws IOException {
        screen.clear();
        var size = screen.getTerminalSize();
        int h = size.getRows(), w = size.getColumns();

        var tg = screen.newTextGraphics();
        String title = "S N A K E";
        tg.putString(w / 2 - title.length() / 2, h / 3, title, SGR.BOLD);
        tg.putString(w / 2 - 6, h / 2, "1. Start Game");
        tg.putString(w / 2 - 4, h / 2 + 1, "2. Quit");
        tg.putString(w / 2 - 14, h - 2, "Use 1/2 or Enter/Space to select");
        screen.refresh();

        while (true) {
            KeyStroke key = screen.readInput();
            if (key.getKeyType() == KeyType.Character) {
                char c = Character.toLowerCase(key.getCharacter());
                if (c == '1' || c == '\n' || c == ' ') return true;
                if (c == '2' || c == 'q' || c == 27) return false;
            }
            if (key.getKeyType() == KeyType.Enter) return true;
            if (key.getKeyType() == KeyType.Escape) return false;
        }
    }

    // ────────────────────────── game over screen ───────────────────────────

    private static void showGameOver(Screen screen, int score) throws IOException {
        screen.clear();
        var size = screen.getTerminalSize();
        int h = size.getRows(), w = size.getColumns();

        String[] lines = {
            "+----------------------+",
            "|     GAME OVER!       |",
            String.format("|   Score: %4d       |", score),
            "|                      |",
            "| Press any key to     |",
            "| return to menu...    |",
            "+----------------------+"
        };

        var tg = screen.newTextGraphics();
        int sy = h / 2 - lines.length / 2;
        for (int i = 0; i < lines.length; i++)
            tg.putString(w / 2 - lines[i].length() / 2, sy + i, lines[i]);
        screen.refresh();
        screen.readInput();
    }

    // ──────────────────────────── border drawing ───────────────────────────

    private static void drawBorder(Screen screen, int gh, int gw) throws IOException {
        var tg = screen.newTextGraphics();
        for (int x = 0; x <= gw + 1; x++) {
            tg.putString(x, 0, "#");
            tg.putString(x, gh + 1, "#");
        }
        for (int y = 0; y <= gh + 1; y++) {
            tg.putString(0, y, "#");
            tg.putString(gw + 1, y, "#");
        }
    }

    // ─────────────────────────── helpers ───────────────────────────────────

    private static boolean inBody(Point[] body, int len, int y, int x) {
        for (int i = 0; i < len; i++)
            if (body[i].y == y && body[i].x == x) return true;
        return false;
    }

    // ─────────────────────────── game loop ─────────────────────────────────

    private static void gameLoop(Screen screen, Random rand) throws IOException {
        var size = screen.getTerminalSize();
        int maxH = size.getRows(), maxW = size.getColumns();
        int gh = maxH - 3;
        int gw = maxW - 2;

        if (gh < 10 || gw < 15) {
            screen.newTextGraphics()
                .putString(0, 0, "Window too small! Need at least 12x17.");
            screen.refresh();
            screen.readInput();
            return;
        }

        // Initial snake: 3 horizontal segments, head at right (moves LEFT)
        int cy = gh / 2, cx = gw / 2;
        Point[] body = new Point[MAX_BODY];
        int len = 3;
        for (int i = 0; i < 3; i++)
            body[i] = new Point(cy, cx + i);
        Point dir = LEFT, lastDir = LEFT;
        int score = 0;

        // Spawn first food
        Point food;
        do {
            food = new Point(rand.nextInt(gh) + 1, rand.nextInt(gw) + 1);
        } while (inBody(body, len, food.y, food.x));

        // Full initial frame
        screen.clear();
        drawBorder(screen, gh, gw);
        var tg = screen.newTextGraphics();
        for (int i = 1; i < len; i++)
            tg.putString(body[i].x, body[i].y, "o");
        tg.putString(body[0].x, body[0].y, "@");
        tg.putString(food.x, food.y, "*");
        tg.putString(1, gh + 2, String.format("Score: %d  |  Q: Quit", score));
        screen.refresh();

        // ── main loop ──
        while (true) {
            // Input polling with ~120 ms tick (like ncurses timeout(120))
            long deadline = System.currentTimeMillis() + 120;
            while (System.currentTimeMillis() < deadline) {
                KeyStroke key = screen.pollInput();
                if (key != null) {
                    if (key.getKeyType() == KeyType.Character) {
                        char c = Character.toLowerCase(key.getCharacter());
                        if (c == 'q') return;
                        Point nd = dir;
                        if      (c == 'w') nd = UP;
                        else if (c == 's') nd = DOWN;
                        else if (c == 'a') nd = LEFT;
                        else if (c == 'd') nd = RIGHT;
                        if (!opposite(nd, lastDir)) dir = nd;
                    } else if (key.getKeyType() == KeyType.ArrowUp)    { if (!opposite(UP,    lastDir)) dir = UP;    }
                    else if (key.getKeyType() == KeyType.ArrowDown)    { if (!opposite(DOWN,  lastDir)) dir = DOWN;  }
                    else if (key.getKeyType() == KeyType.ArrowLeft)    { if (!opposite(LEFT,  lastDir)) dir = LEFT;  }
                    else if (key.getKeyType() == KeyType.ArrowRight)   { if (!opposite(RIGHT, lastDir)) dir = RIGHT; }
                }
                try { Thread.sleep(5); } catch (InterruptedException e) {
                    Thread.currentThread().interrupt(); return;
                }
            }

            // Compute new head position
            int ny = body[0].y + dir.y;
            int nx = body[0].x + dir.x;

            // Collision detection
            if (ny <= 0 || ny >= gh + 1 || nx <= 0 || nx >= gw + 1
                    || inBody(body, len, ny, nx)) {
                showGameOver(screen, score);
                return;
            }

            // Move: insert new head at front
            Point nh = new Point(ny, nx);
            System.arraycopy(body, 0, body, 1, len);
            body[0] = nh;
            len++;

            boolean ate = eq(nh, food);
            if (ate) {
                score++;
                do {
                    food = new Point(rand.nextInt(gh) + 1, rand.nextInt(gw) + 1);
                } while (inBody(body, len, food.y, food.x));
            } else {
                len--;
            }
            lastDir = dir;

            // Incremental rendering
            if (!ate)
                tg.putString(body[len].x, body[len].y, " ");
            if (len > 1)
                tg.putString(body[1].x, body[1].y, "o");
            tg.putString(body[0].x, body[0].y, "@");
            if (ate)
                tg.putString(food.x, food.y, "*");
            tg.putString(1, gh + 2, String.format("Score: %d  |  Q: Quit", score));
            screen.refresh();
        }
    }
}
