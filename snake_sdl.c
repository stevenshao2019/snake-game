/* Snake game using SDL2 — graphical (GUI) version
 * Compile: gcc snake_sdl.c -lSDL2 -lSDL2_ttf -o snake_sdl
 */
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdlib.h>
#include <time.h>

/* ── constants ── */
#define COLS           30
#define ROWS           22
#define CELL           28
#define WINDOW_W       (COLS * CELL)
#define WINDOW_H       (ROWS * CELL + 40)
#define TICK_MS        130
#define MAX_BODY       4096

/* ── colors ── */
static SDL_Color  BG     = {  20,  20,  30, 255 };
static SDL_Color  WALL   = {  70,  70,  90, 255 };
static SDL_Color  SNAKE  = {  50, 220,  80, 255 };
static SDL_Color  HEAD   = {  30, 240,  60, 255 };
static SDL_Color  FOOD   = { 240,  60,  50, 255 };
static SDL_Color  TEXT   = { 220, 220, 220, 255 };
static SDL_Color  TITLE  = {  50, 200, 255, 255 };

/* ── grid helpers ── */
static int gx(int col) { return col * CELL; }
static int gy(int row) { return row * CELL; }

typedef struct { int y, x; } Point;

static int eq(Point a, Point b) { return a.y == b.y && a.x == b.x; }
static int opposite(Point a, Point b) { return a.y + b.y == 0 && a.x + b.x == 0; }

static const Point UP    = { -1,  0 };
static const Point DOWN  = {  1,  0 };
static const Point LEFT  = {  0, -1 };
static const Point RIGHT = {  0,  1 };

/* ── food spawning ── */
static Point spawn_food(Point *body, int len) {
    Point p;
    int ok;
    do {
        p.y = rand() % ROWS;
        p.x = rand() % COLS;
        ok = 1;
        for (int i = 0; i < len; i++)
            if (eq(body[i], p)) { ok = 0; break; }
    } while (!ok);
    return p;
}

/* ── rendering helpers ── */
static void draw_cell(SDL_Renderer *ren, int row, int col, SDL_Color c) {
    SDL_Rect r = { gx(col) + 1, gy(row) + 1, CELL - 2, CELL - 2 };
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(ren, &r);
}

static void draw_border(SDL_Renderer *ren) {
    SDL_SetRenderDrawColor(ren, WALL.r, WALL.g, WALL.b, WALL.a);
    for (int x = 0; x < COLS; x++) {
        SDL_Rect t = { gx(x), 0,       CELL, CELL };
        SDL_Rect b = { gx(x), gy(ROWS-1), CELL, CELL };
        SDL_RenderFillRect(ren, &t);
        SDL_RenderFillRect(ren, &b);
    }
    for (int y = 0; y < ROWS; y++) {
        SDL_Rect l = { 0,       gy(y), CELL, CELL };
        SDL_Rect r = { gx(COLS-1), gy(y), CELL, CELL };
        SDL_RenderFillRect(ren, &l);
        SDL_RenderFillRect(ren, &r);
    }
}

static void render_text_centered(SDL_Renderer *ren, TTF_Font *font,
                                 const char *text, int y, SDL_Color c) {
    SDL_Surface *surf = TTF_RenderUTF8_Blended(font, text, c);
    if (!surf) return;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
    SDL_Rect dst = { (WINDOW_W - surf->w) / 2, y, surf->w, surf->h };
    SDL_RenderCopy(ren, tex, NULL, &dst);
    SDL_FreeSurface(surf);
    SDL_DestroyTexture(tex);
}

/* ── menu ── */
static int show_menu(SDL_Renderer *ren, TTF_Font *font) {
    SDL_Event e;
    while (1) {
        SDL_SetRenderDrawColor(ren, BG.r, BG.g, BG.b, BG.a);
        SDL_RenderClear(ren);

        render_text_centered(ren, font, "S N A K E", WINDOW_H / 3 - 20, TITLE);
        render_text_centered(ren, font, "1. Start Game", WINDOW_H / 2 - 10, TEXT);
        render_text_centered(ren, font, "2. Quit", WINDOW_H / 2 + 20, TEXT);
        render_text_centered(ren, font, "WASD / Arrows to move | Q to quit",
                             WINDOW_H - 50, TEXT);
        SDL_RenderPresent(ren);

        while (SDL_WaitEvent(&e)) {
            if (e.type == SDL_QUIT) return 0;
            if (e.type == SDL_KEYDOWN) {
                int k = e.key.keysym.sym;
                if (k == SDLK_1 || k == SDLK_RETURN || k == SDLK_SPACE) return 1;
                if (k == SDLK_2 || k == SDLK_q || k == SDLK_ESCAPE) return 0;
            }
        }
    }
}

/* ── game over ── */
static void show_game_over(SDL_Renderer *ren, TTF_Font *font, int score) {
    SDL_Event e;
    char buf[64];
    snprintf(buf, sizeof buf, "Score: %d", score);

    SDL_SetRenderDrawColor(ren, BG.r, BG.g, BG.b, BG.a);
    SDL_RenderClear(ren);
    render_text_centered(ren, font, "GAME OVER!", WINDOW_H / 3 - 10, FOOD);
    render_text_centered(ren, font, buf, WINDOW_H / 2 - 10, TITLE);
    render_text_centered(ren, font, "Press any key to return to menu",
                         WINDOW_H / 2 + 30, TEXT);
    SDL_RenderPresent(ren);

    while (SDL_WaitEvent(&e)) {
        if (e.type == SDL_QUIT) return;
        if (e.type == SDL_KEYDOWN) return;
    }
}

/* ── game loop ── */
static void game_loop(SDL_Renderer *ren, TTF_Font *font) {
    int cy = ROWS / 2, cx = COLS / 2;

    Point body[MAX_BODY];
    int len = 3;
    for (int i = 0; i < 3; i++) { body[i].y = cy; body[i].x = cx + i; }
    Point dir = LEFT, last_dir = LEFT;
    int score = 0;

    Point food = spawn_food(body, len);

    /* timing */
    Uint32 last_tick = SDL_GetTicks();

    int running = 1;
    while (running) {
        Uint32 now = SDL_GetTicks();
        if (now - last_tick < TICK_MS) {
            /* event polling during tick wait */
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_QUIT) { running = 0; break; }
                if (e.type == SDL_KEYDOWN) {
                    int k = e.key.keysym.sym;
                    if (k == SDLK_q) { running = 0; break; }
                    Point nd = dir;
                    if (k == SDLK_w || k == SDLK_UP)    nd = UP;
                    if (k == SDLK_s || k == SDLK_DOWN)  nd = DOWN;
                    if (k == SDLK_a || k == SDLK_LEFT)  nd = LEFT;
                    if (k == SDLK_d || k == SDLK_RIGHT) nd = RIGHT;
                    if (!opposite(nd, last_dir)) dir = nd;
                }
            }
            SDL_Delay(5);
            continue;
        }
        last_tick = now;

        /* event polling (catch-up) */
        {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_QUIT) { running = 0; break; }
                if (e.type == SDL_KEYDOWN) {
                    int k = e.key.keysym.sym;
                    if (k == SDLK_q) { running = 0; break; }
                    Point nd = dir;
                    if (k == SDLK_w || k == SDLK_UP)    nd = UP;
                    if (k == SDLK_s || k == SDLK_DOWN)  nd = DOWN;
                    if (k == SDLK_a || k == SDLK_LEFT)  nd = LEFT;
                    if (k == SDLK_d || k == SDLK_RIGHT) nd = RIGHT;
                    if (!opposite(nd, last_dir)) dir = nd;
                }
            }
        }
        if (!running) break;

        /* new head */
        int ny = body[0].y + dir.y;
        int nx = body[0].x + dir.x;

        /* collisions — wall or self */
        if (ny < 1 || ny >= ROWS-1 || nx < 1 || nx >= COLS-1) { show_game_over(ren, font, score); return; }
        {
            int hit = 0;
            for (int i = 0; i < len; i++)
                if (body[i].y == ny && body[i].x == nx) { hit = 1; break; }
            if (hit) { show_game_over(ren, font, score); return; }
        }

        /* move */
        Point old_tail = body[len - 1];
        memmove(body + 1, body, len * sizeof(Point));
        body[0] = (Point){ny, nx};

        int ate = eq(body[0], food);
        if (ate) {
            score++;
            len++;
            food = spawn_food(body, len);
        }
        last_dir = dir;

        /* ── render ── */
        SDL_SetRenderDrawColor(ren, BG.r, BG.g, BG.b, BG.a);
        SDL_RenderClear(ren);

        draw_border(ren);

        for (int i = 1; i < len; i++)
            draw_cell(ren, body[i].y, body[i].x, SNAKE);
        draw_cell(ren, body[0].y, body[0].x, HEAD);
        draw_cell(ren, food.y, food.x, FOOD);

        /* score bar at bottom */
        {
            char buf[64];
            snprintf(buf, sizeof buf, "Score: %d  |  Q: Quit", score);
            render_text_centered(ren, font, buf, ROWS * CELL + 6, TEXT);
        }

        SDL_RenderPresent(ren);
    }
}

/* ── main ── */
int main(void) {
    srand((unsigned)time(NULL));

    if (SDL_Init(SDL_INIT_VIDEO) < 0) { fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }
    if (TTF_Init() < 0)               { fprintf(stderr, "TTF_Init: %s\n", TTF_GetError()); return 1; }

    SDL_Window   *win = SDL_CreateWindow("Snake", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                         WINDOW_W, WINDOW_H, 0);
    if (!win) { fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError()); return 1; }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) { fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError()); return 1; }

    /* Try to load a font — fall back to a system path */
    TTF_Font *font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 20);
    if (!font) font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 20);
    if (!font) { fprintf(stderr, "No font found, try installing fonts-dejavu-core\n"); return 1; }

    int status = 1;
    while (status) {
        if (!show_menu(ren, font)) break;
        game_loop(ren, font);
        SDL_SetRenderDrawColor(ren, BG.r, BG.g, BG.b, BG.a);
        SDL_RenderClear(ren);
        SDL_RenderPresent(ren);
    }

    TTF_CloseFont(font);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    TTF_Quit();
    SDL_Quit();
    return 0;
}
