/* dvlt.h - DevilutionX_32X_SDFX: the lights' core, its definition in C (FX_29, FX_30).
 *
 * The game keeps a light map of the whole level: whenever a light has moved, its old square goes back to the level's
 * own light and every light is put in again.  The core does the picture's part of that for the SH2: the lights' list
 * and the view's corner in, a window of DVLT_W x DVLT_W cells out - for each cell the lowest value any light of the
 * list gives it (15: none).  The SH2 reads the window back and draws with min(the level's own light, the window).
 *
 * A light is the game's (Source/lighting.cpp DoLighting): the tile x, y; the radius 0-15; the offsets -8..7 in
 * eighths of a tile.  Nothing here is a table: lightblock is the whole part of a root, lightradius a division
 * (Source/lighting.cpp lt_reach_check proves both against the game's tables on the host).
 *
 * MIT licence. 2026. */
#ifndef DVLT_H
#define DVLT_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DVLT_W 32        /* the window: DVLT_W x DVLT_W cells */
#define DVLT_MAXLIGHTS 32
#define DVLT_MAP 112     /* the level: 112 x 112 tiles (a cell outside it takes no light) */
typedef struct {
    int16_t x, y;   /* the tile */
    int8_t r;       /* the radius, 0-15 */
    int8_t xoff, yoff; /* -8..7 */
} dvlt_light;
/* win[(cy - y0) * DVLT_W + (cx - x0)] for the cells x0 .. x0 + DVLT_W - 1, y0 .. y0 + DVLT_W - 1; returns the cells
 * gone through (the core's work: its time is about 12 clocks a cell) */
long dvlt_window(int x0, int y0, const dvlt_light *l, int n, uint8_t *win);
#ifdef __cplusplus
}
#endif
#endif
