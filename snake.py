#!/usr/bin/env python3
"""终端贪吃蛇游戏"""

import curses
import random
import time

# 方向常量
UP = (-1, 0)
DOWN = (1, 0)
LEFT = (0, -1)
RIGHT = (0, 1)
DIRECTIONS = {ord('w'): UP, ord('W'): UP, ord('s'): DOWN, ord('S'): DOWN,
              ord('a'): LEFT, ord('A'): LEFT, ord('d'): RIGHT, ord('D'): RIGHT,
              curses.KEY_UP: UP, curses.KEY_DOWN: DOWN,
              curses.KEY_LEFT: LEFT, curses.KEY_RIGHT: RIGHT}
OPPOSITE = {UP: DOWN, DOWN: UP, LEFT: RIGHT, RIGHT: LEFT}


def draw_border(stdscr, h, w):
    for y in range(h):
        stdscr.addch(y, 0, '#')
    for y in range(h - 1):
        stdscr.addch(y, w - 1, '#')
    for x in range(w):
        stdscr.addch(0, x, '#')
    for x in range(w - 1):
        stdscr.addch(h - 1, x, '#')


def get_mid_message(stdscr, text, y_offset=0):
    h, w = stdscr.getmaxyx()
    return w // 2 - len(text) // 2, h // 2 + y_offset


def show_game_over(stdscr, score):
    stdscr.clear()
    h, w = stdscr.getmaxyx()
    lines = ["╔══════════════════════╗",
             "║     GAME OVER!       ║",
             f"║   Score: {score:<4d}       ║",
             "║                      ║",
             "║ Press any key to     ║",
             "║ return to menu...    ║",
             "╚══════════════════════╝"]
    sy = h // 2 - len(lines) // 2
    for i, line in enumerate(lines):
        stdscr.addstr(sy + i, w // 2 - len(line) // 2, line)
    stdscr.refresh()
    stdscr.getch()


def show_menu(stdscr):
    stdscr.clear()
    h, w = stdscr.getmaxyx()
    title = "S N A K E"
    items = ["1. Start Game", "2. Quit"]
    stdscr.addstr(h // 3, w // 2 - len(title) // 2, title, curses.A_BOLD)
    for i, item in enumerate(items):
        stdscr.addstr(h // 2 + i, w // 2 - len(item) // 2, item)
    stdscr.addstr(h - 2, w // 2 - 14, "Use 1/2 or Enter/Space to select")
    stdscr.refresh()

    while True:
        key = stdscr.getch()
        if key in (ord('1'), ord('\n'), ord(' ')):
            return True
        if key in (ord('2'), ord('q'), ord('Q'), 27):
            return False


def game_loop(stdscr):
    curses.curs_set(0)
    stdscr.nodelay(1)
    stdscr.timeout(120)

    max_h, max_w = stdscr.getmaxyx()
    game_h, game_w = max_h - 3, max_w - 2
    if game_h < 10 or game_w < 15:
        stdscr.addstr(0, 0, "Terminal too small! Need at least 12x17.")
        stdscr.refresh()
        stdscr.getch()
        return

    # 初始蛇：3节，水平放置
    body = [(game_h // 2, game_w // 2 + i) for i in range(3)]
    dir_vec = LEFT
    grow_flag = False

    # 生成第一个食物
    food = None
    while food is None or food in body:
        food = (random.randint(1, game_h), random.randint(1, game_w))

    score = 0
    last_dir = LEFT

    # 首帧完整绘制（此后只增量更新消除闪烁）
    stdscr.erase()
    draw_border(stdscr, game_h + 2, game_w + 2)
    for y, x in body[1:]:
        stdscr.addch(y, x, 'o')
    stdscr.addch(body[0][0], body[0][1], '@')
    stdscr.addch(food[0], food[1], '*')
    stdscr.addstr(game_h + 2, 1, f"Score: {score}  |  Q: Quit")
    stdscr.refresh()

    while True:
        # 输入
        key = stdscr.getch()
        if key == ord('q') or key == ord('Q'):
            return
        if key in DIRECTIONS:
            new_dir = DIRECTIONS[key]
            if OPPOSITE.get(new_dir) != last_dir:
                dir_vec = new_dir

        head = body[0]
        nh = head[0] + dir_vec[0]
        nw = head[1] + dir_vec[1]

        # 撞墙
        if nh <= 0 or nh >= game_h + 1 or nw <= 0 or nw >= game_w + 1:
            break

        new_head = (nh, nw)

        # 撞自身
        if new_head in body:
            break

        # 移动
        body.insert(0, new_head)
        ate = new_head == food
        if ate:
            score += 1
            while True:
                food = (random.randint(1, game_h), random.randint(1, game_w))
                if food not in body:
                    break
        else:
            old_tail = body.pop()

        last_dir = dir_vec

        # 增量绘制（只更新变化部分）
        if not ate:
            stdscr.addch(old_tail[0], old_tail[1], ' ')
        if len(body) > 1:
            stdscr.addch(body[1][0], body[1][1], 'o')
        stdscr.addch(new_head[0], new_head[1], '@')
        if ate:
            stdscr.addch(food[0], food[1], '*')

        score_str = f"Score: {score}  |  Q: Quit"
        stdscr.addstr(game_h + 2, 1, score_str)

        stdscr.refresh()


def main(stdscr):
    while True:
        if not show_menu(stdscr):
            break
        game_loop(stdscr)
        # 回到菜单前清屏等待
        stdscr.clear()
        stdscr.refresh()


if __name__ == '__main__':
    curses.wrapper(main)
