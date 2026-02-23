/*
 * rw1_headless.c — Headless (no-op) platform backend for rw2d
 *
 * Implements the interface declared in rw1_win.h with stub functions so that
 * the game logic (rw1_duel.c / robotwar.c) can run on Linux without any
 * graphical output.  Text output goes to stdout; fatal errors go to stderr.
 *
 * Entry point: main() drives rw1_init() then calls rw1_step() in a tight loop
 * until the fight ends or an error occurs.
 */

#include "rw1_duel.h"
#include "rw1_win.h"
#include <stdio.h>
#include <stdlib.h>

/* --- Platform interface stubs ------------------------------------------- */

int WriteShell(char *str) { return printf("%s", str); }

int WriteShellInt(int i) { return printf("%d\n", i); }

int WriteFatal(char *str) {
    fprintf(stderr, "FATAL: %s\n", str);
    exit(1);
}

int WritePixel(int x, int y, long c) {
    (void)x;
    (void)y;
    (void)c;
    return 0;
}

int WriteSprite(char *image) {
    (void)image;
    return 0;
}

int WriteTile(int x, int y, int t, int s) {
    (void)x;
    (void)y;
    (void)t;
    (void)s;
    return 0;
}

/* --- Entry point --------------------------------------------------------- */

/* Strip -t<N> from argv before passing to rw1_init (which rejects unknown flags).
 * Returns max ticks (0 = unlimited). */
static int strip_max_ticks(int *argc, char **argv) {
    int max_ticks = 0;
    int dst = 0;
    for (int i = 0; i < *argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] == 't' && argv[i][2] != '\0') {
            max_ticks = atoi(&argv[i][2]);
        } else {
            argv[dst++] = argv[i];
        }
    }
    *argc = dst;
    return max_ticks;
}

int main(int argc, char **argv) {
    /* Disable stdout/stderr buffering so output is visible immediately,
     * including under wine where the C runtime may choose full buffering. */
    setbuf(stdout, NULL);
    setbuf(stderr, NULL);

    int max_ticks = strip_max_ticks(&argc, argv);

    if (rw1_init(argc, argv) == 0) {
        fprintf(stderr, "rw1_init failed\n");
        return 1;
    }

    rw1_draw(); /* initialises robot map pointers and arena positions */

    int tick = 0;
    while (!EndFight && (max_ticks == 0 || tick < max_ticks)) {
        rw1_step(NULL);
        tick++;
    }

    return 0;
}
