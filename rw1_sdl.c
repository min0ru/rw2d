/*
 * rw1_sdl.c — SDL2 platform backend for rw2d
 *
 * Implements the interface declared in rw1_win.h using SDL2.
 * Tiles are loaded from the resources/ directory at startup.
 * Sprites (robot images) are built from the 8×8 palette passed via WriteSprite.
 *
 * Coordinate system: all x,y values are pixel coordinates on the rendered canvas.
 * Colors passed to WritePixel are in 0x00BBGGRR COLORREF format (Windows legacy).
 */

#include "rw1_duel.h"
#include "rw1_win.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* --- Constants ---------------------------------------------------------- */

#define MAX_SPRITES 256
#define TILE_COUNT 16 /* tile indices 1–15 are valid */
#define FRAME_MS 36   /* ~28 fps, matches original Windows timer */
#define SPR_BEG 0x1000
#define SPR_STP 9

/* 3-bit palette: bit2=R bit1=G bit0=B, all channels 0 or 255 */
static const SDL_Color PALETTE[8] = {
    {0, 0, 0, 255},       /* 0 black   */
    {0, 0, 255, 255},     /* 1 blue    */
    {0, 255, 0, 255},     /* 2 green   */
    {0, 255, 255, 255},   /* 3 cyan    */
    {255, 0, 0, 255},     /* 4 red     */
    {255, 0, 255, 255},   /* 5 magenta */
    {255, 255, 0, 255},   /* 6 yellow  */
    {255, 255, 255, 255}, /* 7 white */
};

/* Tile index → BMP filename stem (index matches TILE_xxx constants) */
static const char *TILE_NAMES[TILE_COUNT] = {
    NULL,      /* 0: unused        */
    "pile1",   /* 1: TILE_PILE1    */
    "pile2",   /* 2: TILE_PILE2    */
    "pile3",   /* 3: TILE_PILE3    */
    "pile4",   /* 4: TILE_PILE4    */
    "pile5",   /* 5: TILE_PILE5    */
    "empty",   /* 6: TILE_EMPTY    */
    "stone1",  /* 7: TILE_STONE1   */
    "stone2",  /* 8: TILE_STONE2   */
    "stone3",  /* 9: TILE_STONE3   */
    "stone4",  /* 10: TILE_STONE4  */
    "stone5",  /* 11: TILE_STONE5  */
    "reactor", /* 12: TILE_REACTOR */
    "hole",    /* 13: TILE_HOLE    */
    "fire",    /* 14: TILE_FIRE    */
    "ball",    /* 15: TILE_BALL    */
};

/* --- Globals ------------------------------------------------------------ */

static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_Texture *g_framebuffer = NULL; /* persistent backing texture (like a GDI DC) */
static SDL_Texture *g_tiles[TILE_COUNT];  /* index = TILE_xxx constant */
static SDL_Texture *g_sprites[MAX_SPRITES];
static int g_sprite_count = 0;
static char g_res_dir[512] = "resources"; /* path to resources/ — set in sdl_init() */

/* --- Internal helpers --------------------------------------------------- */

/* Extract sprite index from negative tile value (mirrors rw1_win.c logic). */
static int sprite_index_from_tile(int t) { return ((-t) & (SPR_BEG - 1)) / SPR_STP; }

/* Create an SDL_Texture from the 8×8 palette-index image.
 * Each byte of img is an index into PALETTE (lower 3 bits used). */
static SDL_Texture *texture_from_sprite(const char *img) {
    SDL_Surface *surf =
        SDL_CreateRGBSurface(0, 8, 8, 32, 0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
    if (!surf)
        return NULL;

    Uint32 *pixels = (Uint32 *)surf->pixels;
    for (int i = 0; i < 64; i++) {
        const SDL_Color *c = &PALETTE[(unsigned char)img[i] & 7];
        pixels[i] = SDL_MapRGBA(surf->format, c->r, c->g, c->b, 255);
    }

    SDL_Texture *tex = SDL_CreateTextureFromSurface(g_renderer, surf);
    SDL_FreeSurface(surf);
    return tex;
}

/* Load one tile BMP as a texture; returns NULL on failure (non-fatal). */
static SDL_Texture *load_tile_texture(const char *stem) {
    char path[600];
    snprintf(path, sizeof(path), "%s/%s.bmp", g_res_dir, stem);
    SDL_Surface *surf = SDL_LoadBMP(path);
    if (!surf) {
        fprintf(stderr, "warn: cannot load %s: %s\n", path, SDL_GetError());
        return NULL;
    }
    SDL_Texture *tex = SDL_CreateTextureFromSurface(g_renderer, surf);
    SDL_FreeSurface(surf);
    return tex;
}

/* Initialise SDL, window, and renderer. Window is sized to the arena. */
static int sdl_init(void) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return -1;
    }

    int w = DDX * RW1SIZE;
    int h = DDY * RW1SIZE;
    g_window = SDL_CreateWindow("Robot Warfare 2D", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                w, h, 0);
    if (!g_window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        return -1;
    }

    /* Request render-target support so we can use g_framebuffer as a persistent canvas. */
    g_renderer =
        SDL_CreateRenderer(g_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_TARGETTEXTURE);
    if (!g_renderer) {
        /* Fall back to software renderer (offscreen driver, CI, etc.). */
        g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_SOFTWARE);
        if (!g_renderer) {
            fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
            return -1;
        }
    }

    /* Persistent off-screen framebuffer that survives SDL_RenderPresent.
     * WriteTile / WritePixel always draw into this texture so static tiles are
     * retained between frames, matching the original GDI retained-rendering model. */
    g_framebuffer =
        SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, w, h);
    if (!g_framebuffer) {
        fprintf(stderr, "SDL_CreateTexture (framebuffer): %s\n", SDL_GetError());
        return -1;
    }
    /* Clear framebuffer to black and make it the active render target. */
    SDL_SetRenderTarget(g_renderer, g_framebuffer);
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_RenderClear(g_renderer);

    /* Locate the resources/ directory.
     * Try, in order:
     *   1. <exe_dir>/resources/  — works when binary is run from any working dir
     *      (CLion cmake-build-debug/, installed prefix, etc.)
     *   2. resources/             — fallback for running from the project root
     * SDL_GetBasePath() returns the directory containing the executable. */
    char *base = SDL_GetBasePath();
    if (base) {
        char candidate[600];
        snprintf(candidate, sizeof(candidate), "%sresources", base);
        SDL_free(base);
        struct stat st;
        if (stat(candidate, &st) == 0 && S_ISDIR(st.st_mode))
            snprintf(g_res_dir, sizeof(g_res_dir), "%s", candidate);
        /* else: keep default "resources" (relative to working dir) */
    }

    /* Load tile textures */
    for (int i = 1; i < TILE_COUNT; i++)
        g_tiles[i] = load_tile_texture(TILE_NAMES[i]);

    return 0;
}

static void sdl_cleanup(void) {
    for (int i = 0; i < g_sprite_count; i++)
        if (g_sprites[i])
            SDL_DestroyTexture(g_sprites[i]);
    for (int i = 1; i < TILE_COUNT; i++)
        if (g_tiles[i])
            SDL_DestroyTexture(g_tiles[i]);
    if (g_framebuffer)
        SDL_DestroyTexture(g_framebuffer);
    if (g_renderer)
        SDL_DestroyRenderer(g_renderer);
    if (g_window)
        SDL_DestroyWindow(g_window);
    SDL_Quit();
}

/* --- Platform interface ------------------------------------------------- */

int WriteShell(char *str) { return printf("%s", str); }

int WriteShellInt(int i) { return printf("%d\n", i); }

int WriteFatal(char *str) {
    fprintf(stderr, "FATAL: %s\n", str);
    if (g_window)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Fatal Error", str, g_window);
    return 1;
}

int WritePixel(int x, int y, long c) {
    /* Color is in 0x00BBGGRR COLORREF format */
    Uint8 r = (Uint8)(c & 0xFF);
    Uint8 g = (Uint8)((c >> 8) & 0xFF);
    Uint8 b = (Uint8)((c >> 16) & 0xFF);
    SDL_SetRenderDrawColor(g_renderer, r, g, b, 255);
    SDL_RenderDrawPoint(g_renderer, x, y);
    return 1;
}

int WriteSprite(char *image) {
    if (g_sprite_count >= MAX_SPRITES)
        return -1;
    g_sprites[g_sprite_count] = texture_from_sprite(image);
    return g_sprite_count++;
}

int WriteTile(int x, int y, int t, int s) {
    SDL_Rect dst = {x, y, s, s};

    if (t < 0) {
        int idx = sprite_index_from_tile(t);
        if (idx >= 0 && idx < g_sprite_count && g_sprites[idx])
            SDL_RenderCopy(g_renderer, g_sprites[idx], NULL, &dst);
        return 1;
    }

    if (t >= 1 && t < TILE_COUNT && g_tiles[t]) {
        SDL_RenderCopy(g_renderer, g_tiles[t], NULL, &dst);
        return 1;
    }
    return 0;
}

/* --- Render verification ------------------------------------------------ */

/* Read the framebuffer pixels and count non-black ones.
 * Returns the count, or -1 on error.
 * Used by --check-render to assert the arena was actually painted. */
static int count_nonblack_pixels(void) {
    int w = DDX * RW1SIZE;
    int h = DDY * RW1SIZE;
    Uint32 *pixels = (Uint32 *)malloc((size_t)(w * h) * sizeof(Uint32));
    if (!pixels)
        return -1;

    SDL_SetRenderTarget(g_renderer, g_framebuffer);
    int rc = SDL_RenderReadPixels(g_renderer, NULL, SDL_PIXELFORMAT_RGBA8888, pixels,
                                  w * (int)sizeof(Uint32));
    SDL_SetRenderTarget(g_renderer, NULL);
    if (rc != 0) {
        free(pixels);
        return -1;
    }

    int count = 0;
    for (int i = 0; i < w * h; i++) {
        /* RGBA8888: mask out alpha channel, check RGB */
        if ((pixels[i] & 0xFFFFFF00u) != 0)
            count++;
    }
    free(pixels);
    return count;
}

/* --- Entry point -------------------------------------------------------- */

int main(int argc, char **argv) {
    /* Strip -t<N> and --check-render from argv before rw1_init sees them. */
    int max_ticks = 0;
    int check_render = 0;
    int new_argc = 0;
    for (int i = 0; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] == 't' && argv[i][2] != '\0')
            max_ticks = atoi(&argv[i][2]);
        else if (strcmp(argv[i], "--check-render") == 0)
            check_render = 1;
        else
            argv[new_argc++] = argv[i];
    }

    if (rw1_init(new_argc, argv) == 0) {
        fprintf(stderr, "rw1_init failed\n");
        return 1;
    }

    if (sdl_init() != 0)
        return 1;

    rw1_draw();

    if (check_render) {
        /* Verify the framebuffer has non-black pixels after the initial draw.
         * A fully-black framebuffer means tiles were never painted (rendering bug). */
        int nonblack = count_nonblack_pixels();
        if (nonblack <= 0) {
            fprintf(stderr, "RENDER CHECK FAILED: framebuffer is all black (nonblack=%d)\n",
                    nonblack);
            sdl_cleanup();
            return 1;
        }
        printf("RENDER CHECK OK: %d non-black pixels in initial frame\n", nonblack);
        sdl_cleanup();
        return 0;
    }

    /* Blit initial framebuffer state to screen. */
    SDL_SetRenderTarget(g_renderer, NULL);
    SDL_RenderCopy(g_renderer, g_framebuffer, NULL, NULL);
    SDL_RenderPresent(g_renderer);

    SDL_Event ev;
    int tick = 0;
    while (!EndFight && (max_ticks == 0 || tick < max_ticks)) {
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT)
                goto done;
        }
        /* Draw into the persistent framebuffer (retained rendering). */
        SDL_SetRenderTarget(g_renderer, g_framebuffer);
        rw1_step(NULL);
        /* Blit framebuffer to screen. */
        SDL_SetRenderTarget(g_renderer, NULL);
        SDL_RenderCopy(g_renderer, g_framebuffer, NULL, NULL);
        SDL_RenderPresent(g_renderer);
        SDL_Delay(FRAME_MS);
        tick++;
    }

done:
    sdl_cleanup();
    return 0;
}
