/* Snake game in C using ncurses
 * Compile: gcc snake.c -lncurses -o snake_c
 */

#include <curses.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct { int y, x; } Point;

#define MAX_BODY 4096
#define TICK_MS 120

static const Point UP    = { -1,  0 };
static const Point DOWN  = {  1,  0 };
static const Point LEFT  = {  0, -1 };
static const Point RIGHT = {  0,  1 };

static int eq(Point a, Point b) { return a.y == b.y && a.x == b.x; }
static int opposite(Point a, Point b) { return a.y + b.y == 0 && a.x + b.x == 0; }

/* ── rendering helpers ── */

static void draw_border(int gh, int gw) {
    for (int x = 0; x <= gw + 1; x++) {
        mvaddch(0, x, '#');
        mvaddch(gh + 1, x, '#');
    }
    for (int y = 0; y <= gh + 1; y++) {
        mvaddch(y, 0, '#');
        mvaddch(y, gw + 1, '#');
    }
}

static int in_body(Point *body, int len, int y, int x) {
    for (int i = 0; i < len; i++)
        if (body[i].y == y && body[i].x == x) return 1;
    return 0;
}

/* ── food spawning ── */

static Point spawn_food(Point *body, int len, int gh, int gw) {
    Point p;
    do { p.y = rand() % gh + 1; p.x = rand() % gw + 1; } while (in_body(body, len, p.y, p.x));
    return p;
}

/* ── screens ── */

static int show_menu(void) {
    clear();
    int h, w; getmaxyx(stdscr, h, w);
    mvprintw(h / 3,     w / 2 - 4, "S N A K E");
    mvprintw(h / 2,     w / 2 - 6, "1. Start Game");
    mvprintw(h / 2 + 1, w / 2 - 4, "2. Quit");
    mvprintw(h - 2,     w / 2 - 14, "Use 1/2 or Enter/Space to select");
    refresh();

    nodelay(stdscr, FALSE);
    while (1) {
        int c = getch();
        if (c == '1' || c == '\n' || c == ' ')  return 1;
        if (c == '2' || c == 'q' || c == 'Q' || c == 27) return 0;
    }
}

static void show_game_over(int score) {
    clear();
    int h, w; getmaxyx(stdscr, h, w);
    const char *lines[] = {
        "+----------------------+",
        "|     GAME OVER!       |",
        "|   Score: %4d       |",
        "|                      |",
        "| Press any key to     |",
        "| return to menu...    |",
        "+----------------------+"
    };
    int n = sizeof lines / sizeof lines[0];
    int sy = h / 2 - n / 2;
    for (int i = 0; i < n; i++) {
        if (i == 2) mvprintw(sy + i, w / 2 - 14, lines[i], score);
        else        mvprintw(sy + i, w / 2 - (int)strlen(lines[i]) / 2, lines[i]);
    }
    refresh();
    nodelay(stdscr, FALSE);
    getch();
}

/* ── game loop ── */

static void game_loop(void) {
    curs_set(0);
    int max_h, max_w; getmaxyx(stdscr, max_h, max_w);
    int gh = max_h - 3, gw = max_w - 2;

    if (gh < 10 || gw < 15) {
        mvprintw(0, 0, "Window too small! Need at least 12x17.");
        refresh(); getch(); return;
    }

    /* initial snake: 3 segments, head at right (moving LEFT) */
    int cy = gh / 2, cx = gw / 2;
    Point body[MAX_BODY];
    int len = 3;
    for (int i = 0; i < 3; i++) { body[i].y = cy; body[i].x = cx + i; }
    Point dir = LEFT, last_dir = LEFT;
    int score = 0;

    Point food = spawn_food(body, len, gh, gw);

    /* full initial frame */
    clear();
    draw_border(gh, gw);
    for (int i = 1; i < len; i++) mvaddch(body[i].y, body[i].x, 'o');
    mvaddch(body[0].y, body[0].x, '@');
    mvaddch(food.y, food.x, '*');
    mvprintw(gh + 1, 1, "Score: %d  |  Q: Quit", score);
    refresh();

    timeout(TICK_MS);

    while (1) {
        /* input */
        int c = getch();
        if (c == 'q' || c == 'Q') return;

        Point nd = dir;
        switch (c) {
        case 'w': case 'W': nd = UP;    break;
        case 's': case 'S': nd = DOWN;  break;
        case 'a': case 'A': nd = LEFT;  break;
        case 'd': case 'D': nd = RIGHT; break;
        case KEY_UP:    nd = UP;    break;
        case KEY_DOWN:  nd = DOWN;  break;
        case KEY_LEFT:  nd = LEFT;  break;
        case KEY_RIGHT: nd = RIGHT; break;
        case ERR: break;  /* timeout: no key pressed */
        }
        if (!opposite(nd, last_dir)) dir = nd;

        /* new head */
        int ny = body[0].y + dir.y;
        int nx = body[0].x + dir.x;

        /* collisions */
        if (ny <= 0 || ny >= gh + 1 || nx <= 0 || nx >= gw + 1 || in_body(body, len, ny, nx)) {
            show_game_over(score);
            return;
        }

        /* move: shift body right, insert new head at 0 */
        Point old_tail = body[len - 1];
        memmove(body + 1, body, len * sizeof(Point));
        body[0] = (Point){ny, nx};

        int ate = eq(body[0], food);
        if (ate) {
            score++;
            len++;
            food = spawn_food(body, len, gh, gw);
        }
        last_dir = dir;

        /* incremental draw */
        if (!ate) mvaddch(old_tail.y, old_tail.x, ' ');
        if (len > 1) mvaddch(body[1].y, body[1].x, 'o');
        mvaddch(body[0].y, body[0].x, '@');
        if (ate) mvaddch(food.y, food.x, '*');
        mvprintw(gh + 1, 1, "Score: %d  |  Q: Quit    ", score);
        refresh();
    }
}

/* ── main ── */

int main(void) {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    srand((unsigned)time(NULL));

    while (1) {
        if (!show_menu()) break;
        game_loop();
        clear();
        refresh();
    }

    endwin();
    return 0;
}
