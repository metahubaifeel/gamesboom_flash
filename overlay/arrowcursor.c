/* Single native arrow cursor shim. Replaces the old two-layer crosshair shim:
 * SDL's own cursor draws one arrow; no GL overlay cursor is painted. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stddef.h>

typedef void *(*create_system_cursor_fn)(int);
typedef int (*show_cursor_fn)(int);

void *SDL_CreateSystemCursor(int id) {
    static create_system_cursor_fn real;
    if (!real) real = (create_system_cursor_fn)dlsym(RTLD_NEXT, "SDL_CreateSystemCursor");
    if (!real) return NULL;
    /* SDL_SYSTEM_CURSOR_ARROW == 0, regardless of what cursor type the app asked for. */
    (void)id;
    return real(0);
}

int SDL_ShowCursor(int toggle) {
    static show_cursor_fn real;
    if (!real) real = (show_cursor_fn)dlsym(RTLD_NEXT, "SDL_ShowCursor");
    if (!real) return -1;
    return real(toggle);
}
