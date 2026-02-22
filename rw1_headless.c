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

int main(int argc, char **argv) {
    if (rw1_init(argc, argv) != 0) {
        fprintf(stderr, "rw1_init failed\n");
        return 1;
    }

    while (!EndFight)
        rw1_step(NULL);

    return 0;
}
