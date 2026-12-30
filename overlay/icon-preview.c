/* Offline preview of menu-theme.h glyphs; no window, no GPU. */
#include <SDL.h>
#include <stdio.h>
typedef struct _TTF_Font TTF_Font;
static float ui_density = 1.6f;
static const int ui_alpha = 255;
static int TTF_SizeUTF8(TTF_Font *f, const char *s, int *w, int *h) {
    (void)f; (void)s; (void)h; if (w) *w = 0; return 0;
}
static int ui_px(int v) { return (int)(v * ui_density + 0.5f); }
#include "menu-theme.h"

int main(void) {
    if (SDL_Init(0) != 0) { fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 2; }
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1024, 768, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) { fprintf(stderr, "surface: %s\n", SDL_GetError()); return 2; }
    SDL_Renderer *r = SDL_CreateSoftwareRenderer(s);
    if (!r) { fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 2; }

    ink(r, 10, 10, 12, 255); SDL_RenderClear(r);
    ink(r, 16, 26, 44, 255); SDL_Rect bar = {0, 0, ui_px(640), ui_px(42)}; SDL_RenderFillRect(r, &bar);
    ink(r, 42, 44, 50, 255); SDL_Rect edge = {0, ui_px(41), ui_px(640), ui_px(1)}; SDL_RenderFillRect(r, &edge);

    for (int i = 0; i < 8; i++) {
        int ry = 58 + 36 * i;
        if (i == 4) {
            ink(r, 26, 28, 33, 255); SDL_Rect sel = {0, ui_px(ry), ui_px(640), ui_px(35)}; SDL_RenderFillRect(r, &sel);
            ink(r, 107, 231, 205, 255); SDL_Rect b2 = {ui_px(6), ui_px(ry + 4), ui_px(3), ui_px(27)}; SDL_RenderFillRect(r, &b2);
        }
        ink(r, 34, 35, 40, 255); SDL_Rect sep = {ui_px(22), ui_px(ry + 35), ui_px(596), ui_px(1)}; SDL_RenderFillRect(r, &sep);
        if (i == 4) ink(r, 107, 231, 205, 255); else ink(r, 140, 146, 158, 255);
        icon(r, i, 23, ry + 9, 17);
    }

    SDL_DestroyRenderer(r);
    if (SDL_SaveBMP(s, "/tmp/icons.bmp") != 0) { fprintf(stderr, "bmp: %s\n", SDL_GetError()); return 2; }
    SDL_FreeSurface(s);

    /* 4x zoom sheet for judging shapes. */
    ui_density = 4.0f;
    s = SDL_CreateRGBSurfaceWithFormat(0, 1024, 140, 32, SDL_PIXELFORMAT_ARGB8888);
    r = SDL_CreateSoftwareRenderer(s);
    ink(r, 10, 10, 12, 255); SDL_RenderClear(r);
    for (int i = 0; i < 8; i++) {
        ink(r, 107, 231, 205, 255);
        icon(r, i, 6 + i * 30, 4, 17);
    }
    SDL_DestroyRenderer(r);
    if (SDL_SaveBMP(s, "/tmp/icons-zoom.bmp") != 0) { fprintf(stderr, "bmp: %s\n", SDL_GetError()); return 2; }
    SDL_FreeSurface(s);
    SDL_Quit();
    puts("OK /tmp/icons.bmp /tmp/icons-zoom.bmp");
    return 0;
}
