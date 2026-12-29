/* dvlt.c - the lights' core in C: see dvlt.h.  Written as the hardware will do it - a cell at a time, a root by
 * steps, no table - so the RTL is this, state for state. */
#include "dvlt.h"
#include <string.h>

/* the whole part of the root of q (q < 32768): 8 steps, a bit of the answer each */
static int root(int q)
{
    int r = 0;
    for (int b = 128; b; b >>= 1)
        if ((r + b) * (r + b) <= q)
            r += b;
    return r;
}
/* the light a cell takes: the distance d (eighths of a tile) under the radius r */
static int level(int r, int d)
{
    if (d > (r + 1) * 8)
        return 15;
    return (30 * d + 8 * (r + 1)) / (16 * (r + 1)); /* (16 divisors: a multiply by a constant in the hardware) */
}
static void put(uint8_t *win, int x0, int y0, int cx, int cy, int v)
{
    if ((unsigned)cx >= DVLT_MAP || (unsigned)cy >= DVLT_MAP)
        return;
    cx -= x0, cy -= y0;
    if ((unsigned)cx >= DVLT_W || (unsigned)cy >= DVLT_W)
        return;
    if (v < win[cy * DVLT_W + cx])
        win[cy * DVLT_W + cx] = (uint8_t)v;
}
/* the game's RotateRadius: the offsets turned a quarter for the next quarter of the light */
static void turn(int *x, int *y, int *dx, int *dy, int *lx, int *ly, int *bx, int *by)
{
    int s;
    *bx = 0, *by = 0;
    s = *dx, *dx = 7 - *dy, *dy = s;
    s = *lx, *lx = 7 - *ly, *ly = s;
    *x = *dx - *lx, *y = *dy - *ly;
    if (*x < 0) *x += 8, *bx = 1;
    if (*y < 0) *y += 8, *by = 1;
}
long dvlt_window(int x0, int y0, const dvlt_light *l, int n, uint8_t *win)
{
    long cells = 0;
    memset(win, 15, DVLT_W * DVLT_W);
    for (int i = 0; i < n; i++) {
        int X = l[i].x, Y = l[i].y, xoff = l[i].xoff, yoff = l[i].yoff;
        const int r = l[i].r;
        int dx, dy, lx = 0, ly = 0, bx = 0, by = 0;
        if (xoff < 0) xoff += 8, X--;
        if (yoff < 0) yoff += 8, Y--;
        dx = xoff, dy = yoff;
        /* how far each way: 15, the level's edge, and no further than the light reaches (radius + 2) */
        int min_x = X - 15 < 0 ? X + 1 : 15, max_x = X + 15 > DVLT_MAP ? DVLT_MAP - X : 15;
        int min_y = Y - 15 < 0 ? Y + 1 : 15, max_y = Y + 15 > DVLT_MAP ? DVLT_MAP - Y : 15;
        const int lim = r + 3;
        if (min_x > lim) min_x = lim;
        if (max_x > lim) max_x = lim;
        if (min_y > lim) min_y = lim;
        if (max_y > lim) max_y = lim;
        put(win, x0, y0, X, Y, 0);
        for (int q = 0; q < 4; q++) {
            const int ny = q == 0 || q == 3 ? min_y : max_y, nx = q < 2 ? max_x : min_x;
            for (int y = 0; y < ny; y++)
                for (int x = 1; x < nx; x++) {
                    /* lightblock[xoff + 8 * yoff][y + by][x + bx] */
                    const int a = 8 * (x + bx) - yoff, b = 8 * (y + by) - xoff;
                    const int d = root(a * a + b * b);
                    cells++;
                    if (d < 128) {
                        const int v = level(r, d);
                        switch (q) {
                        case 0: put(win, x0, y0, X + x, Y + y, v); break;
                        case 1: put(win, x0, y0, X + y, Y - x, v); break;
                        case 2: put(win, x0, y0, X - x, Y - y, v); break;
                        default: put(win, x0, y0, X - y, Y + x, v); break;
                        }
                    }
                }
            turn(&xoff, &yoff, &dx, &dy, &lx, &ly, &bx, &by);
        }
    }
    return cells;
}
