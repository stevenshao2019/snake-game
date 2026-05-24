#!/usr/bin/env perl
# Snake game — Perl (Curses terminal) version
# Run: perl snake_perl.pl
use strict;
use warnings;
use Curses;

use constant {
    MAX_BODY => 4096,
    TICK_MS  => 120,
};

my $UP    = { y => -1, x =>  0 };
my $DOWN  = { y =>  1, x =>  0 };
my $LEFT  = { y =>  0, x => -1 };
my $RIGHT = { y =>  0, x =>  1 };

sub eq_point  { my ($a, $b) = @_; return $a->{y} == $b->{y} && $a->{x} == $b->{x}; }
sub opposite  { my ($a, $b) = @_; return $a->{y} + $b->{y} == 0 && $a->{x} + $b->{x} == 0; }

sub mc { move($_[0], $_[1]); addch($_[2]); }
sub ms { move($_[0], $_[1]); addstr($_[2]); }

sub draw_border {
    my ($gh, $gw) = @_;
    for my $x (0 .. $gw + 1) {
        mc(0, $x, '#'); mc($gh + 1, $x, '#');
    }
    for my $y (0 .. $gh + 1) {
        mc($y, 0, '#'); mc($y, $gw + 1, '#');
    }
}

sub in_body {
    my ($body, $len, $y, $x) = @_;
    for my $i (0 .. $len - 1) {
        return 1 if $body->[$i]{y} == $y && $body->[$i]{x} == $x;
    }
    return 0;
}

sub spawn_food {
    my ($body, $len, $gh, $gw) = @_;
    my $p;
    do { $p = { y => int(rand($gh)) + 1, x => int(rand($gw)) + 1 }; }
        while (in_body($body, $len, $p->{y}, $p->{x}));
    return $p;
}

sub show_menu {
    clear();
    my $h = LINES;
    my $w = COLS;
    my $sy = int($h / 3);
    my $sx = int($w / 2);
    ms($sy,     $sx - 4, "S N A K E");
    ms($sy + 3, $sx - 6, "1. Start Game");
    ms($sy + 4, $sx - 4, "2. Quit");
    ms($h - 2,  $sx - 15, "Use 1/2 or Enter/Space to select");
    refresh();

    nodelay(stdscr, 0);
    while (1) {
        my $c = getch();
        return 1 if ($c eq '1' || $c eq "\n" || $c eq ' ');
        return 0 if ($c eq '2' || $c eq 'q' || $c eq 'Q' || $c eq "\e");
    }
}

sub show_game_over {
    my $score = shift;
    clear();
    my $h = LINES;
    my $w = COLS;
    my @lines = (
        "+----------------------+",
        "|     GAME OVER!       |",
        sprintf("|   Score: %4d       |", $score),
        "|                      |",
        "| Press any key to     |",
        "| return to menu...    |",
        "+----------------------+",
    );
    my $n = scalar @lines;
    my $sy = int($h / 2 - $n / 2);
    for my $i (0 .. $#lines) {
        ms($sy + $i, int($w / 2 - length($lines[$i]) / 2), $lines[$i]);
    }
    refresh();
    nodelay(stdscr, 0);
    getch();
}

sub game_loop {
    curs_set(0);
    my $max_h = LINES;
    my $max_w = COLS;
    my $gh = $max_h - 3;
    my $gw = $max_w - 2;

    if ($gh < 10 || $gw < 15) {
        ms(0, 0, "Window too small!");
        refresh();
        getch();
        return;
    }

    my $cy = int($gh / 2);
    my $cx = int($gw / 2);
    my @body;
    for my $i (0 .. 2) { push @body, { y => $cy, x => $cx + $i }; }
    my $dir      = $LEFT;
    my $last_dir = $LEFT;
    my $score    = 0;

    my $food = spawn_food(\@body, scalar @body, $gh, $gw);

    clear();
    draw_border($gh, $gw);
    for my $i (1 .. $#body) { mc($body[$i]{y}, $body[$i]{x}, 'o'); }
    mc($body[0]{y}, $body[0]{x}, '@');
    mc($food->{y}, $food->{x}, '*');
    ms($gh + 1, 1, "Score: 0  |  q: Quit");
    refresh();

    timeout(TICK_MS);

    while (1) {
        my $c = getch();
        return if ($c eq 'q' || $c eq 'Q');

        my $nd = $dir;
        if    ($c eq 'w' || $c eq 'W' || $c eq KEY_UP)    { $nd = $UP; }
        elsif ($c eq 's' || $c eq 'S' || $c eq KEY_DOWN)  { $nd = $DOWN; }
        elsif ($c eq 'a' || $c eq 'A' || $c eq KEY_LEFT)  { $nd = $LEFT; }
        elsif ($c eq 'd' || $c eq 'D' || $c eq KEY_RIGHT) { $nd = $RIGHT; }
        $dir = $nd unless opposite($nd, $last_dir);

        my $ny = $body[0]{y} + $dir->{y};
        my $nx = $body[0]{x} + $dir->{x};

        if ($ny <= 0 || $ny >= $gh + 1 || $nx <= 0 || $nx >= $gw + 1
            || in_body(\@body, scalar @body, $ny, $nx)) {
            show_game_over($score);
            return;
        }

        my $old_tail = pop @body;
        unshift @body, { y => $ny, x => $nx };

        my $ate = eq_point($body[0], $food);
        if ($ate) {
            $score++;
            push @body, $old_tail;  # grow
            $food = spawn_food(\@body, scalar @body, $gh, $gw);
        }

        $last_dir = $dir;

        if (!$ate) { mc($old_tail->{y}, $old_tail->{x}, ' '); }
        if ($#body >= 1) { mc($body[1]{y}, $body[1]{x}, 'o'); }
        mc($body[0]{y}, $body[0]{x}, '@');
        if ($ate) { mc($food->{y}, $food->{x}, '*'); }
        ms($gh + 1, 1, sprintf("Score: %d  |  q: Quit    ", $score));
        refresh();
    }
}

# main
initscr();
cbreak();
noecho();
keypad(stdscr, 1);
srand(time());

while (1) {
    last unless show_menu();
    game_loop();
    clear();
    refresh();
}

endwin();
