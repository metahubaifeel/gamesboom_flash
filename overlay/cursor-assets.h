/* Hand-authored cursor masks: 1x (12x18) and 2x (24x36).
 * Monochrome outline (#) + fill (X). White tip is at bitmap cell (1,1);
 * at 2x it is cell (2,2). The renderer subtracts that hotspot so the
 * visual tip lands exactly on SDL's reported pointer coordinate. */
#define CURSOR_1X_W 12
#define CURSOR_1X_H 18
#define CURSOR_2X_W 24
#define CURSOR_2X_H 36
#define CURSOR_HOTSPOT 1
static const char *const CURSOR_1X[] = {
    "###.........",
    "#X##........",
    "#XX##.......",
    "#XXX##......",
    "#XXXX##.....",
    "#XXXXX##....",
    "#XXXXXX##...",
    "#XXXXXXX##..",
    "#XXXXXXXX##.",
    "#XXXXXXXXX##",
    "#XXXXXXXXXX#",
    "#XXXXXX#####",
    "#XXX#XX#....",
    "#XX##XX#....",
    "#X###XX#....",
    "###.#XX#....",
    "....#XX#....",
    "....####....",
};
static const char *const CURSOR_2X[] = {
    "######..................",
    "######..................",
    "##XX####................",
    "##XX####................",
    "##XXXX####..............",
    "##XXXX####..............",
    "##XXXXXX####............",
    "##XXXXXX####............",
    "##XXXXXXXX####..........",
    "##XXXXXXXX####..........",
    "##XXXXXXXXXX####........",
    "##XXXXXXXXXX####........",
    "##XXXXXXXXXXXX####......",
    "##XXXXXXXXXXXX####......",
    "##XXXXXXXXXXXXXX####....",
    "##XXXXXXXXXXXXXX####....",
    "##XXXXXXXXXXXXXXXX####..",
    "##XXXXXXXXXXXXXXXX####..",
    "##XXXXXXXXXXXXXXXXXX####",
    "##XXXXXXXXXXXXXXXXXX####",
    "##XXXXXXXXXXXXXXXXXXXX##",
    "##XXXXXXXXXXXXXXXXXXXX##",
    "##XXXXXXXXXXXX##########",
    "##XXXXXXXXXXXX##########",
    "##XXXXXX##XXXX##........",
    "##XXXXXX##XXXX##........",
    "##XXXX####XXXX##........",
    "##XXXX####XXXX##........",
    "##XX######XXXX##........",
    "##XX######XXXX##........",
    "######..##XXXX##........",
    "######..##XXXX##........",
    "........##XXXX##........",
    "........##XXXX##........",
    "........########........",
    "........########........",
};
