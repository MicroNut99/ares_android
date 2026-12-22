/* rrfx_facade.inc - a building's facade with the original's picture on it (Road Rash CD32X docs/25): the face between
   the far end of the strip (column fx, from ft down to fy) and the near end (nx, nt to ny) takes its picture whole, as
   the original's 0x0040c770 maps it (u across from the far end, v down from the top), u in the perspective of the two
   ends' scales (sf far, sn near), one screen column at a time: a column is at one depth, so v is straight down it.
   One text for the three renderers (rrfx_tunnel.inc's T_ macros), and:
     T_SDIV(a, b)   a / b, the fraction dropped (b never 0 here)
     T_SPAN(bottom, src, w, u, du, v, dv, xs, xe, ys, ye)
                    columns xs..xe-1, rows ys..ye-1: the picture's byte at src + (v >> 16) * w + (u >> 16), u += du a
                    column, v += dv a row (16.16); 0 is see-through; the strip's fog as the scenery's
     T_CX0 T_CX1    the columns this renderer draws (the SH2s: a half each)
   and an int fac_new (set to 1 at each facade: the firmware sets its picture unit's source again).
   The picture: IMG.BIN's entry pic - 1 (SCENE.BIN: kind 0, a side's colour 1 and 3 its number + 1, high and low). */

static T_ADDR fac_img;          /* IMG.BIN; 0: the facades in their one colour (MODE bit 4 clear, the options' BUILDING ART) */

#ifndef FAC_MIN_H
#define FAC_MIN_H 48
#endif
/* 1: drawn; 0: the facade is under FAC_MIN_H pixels high at its near end - the caller draws it in its one colour (a far
   facade in its picture is many short runs: in a street the run-length words doubled, the SH2's copy with them) */
static int facade(T_ARG int bottom, uint32_t pic, int fx, int ft, int fy, int nx, int nt, int ny, int32_t sf, int32_t sn)
{
    if (ny - nt < FAC_MIN_H) return 0;
    T_ADDR en = fac_img + 8 + (T_ADDR)(pic - 1) * 16;
    int tw = (int)(T_RD8(en + 4) << 8 | T_RD8(en + 5)), th = (int)(T_RD8(en + 6) << 8 | T_RD8(en + 7));
    T_ADDR src = fac_img + (T_ADDR)(T_RD8(en) << 24 | T_RD8(en + 1) << 16 | T_RD8(en + 2) << 8 | T_RD8(en + 3));
    int dx = nx - fx;
    if (tw < 1 || th < 1 || dx == 0) return 1;
    int adx = dx < 0 ? -dx : dx, dt = nt - ft, db = ny - fy;
    if (dt < 0) dt = -dt;
    if (db < 0) db = -db;
    /* columns in pieces of 1-32 (a power of two) as wide as the top and bottom move two pixels at most across: a
       column at a time cost 7 ms of the core's frame in a street; each piece is one picture unit and two divisions */
    int span = dt > db ? dt : db, sh = 0;
    while (sh < 5 && T_MUL(span, 2 << sh) <= 2 * adx) sh++;
    int step = 1 << sh;
    int xl = fx < nx ? fx : nx, x1 = fx < nx ? nx : fx;
    if (x1 > T_CX1) x1 = T_CX1;
    int x = xl;                                         /* (the pieces counted from the facade's own left: the same pieces
                                                           whichever columns a renderer draws) */
    if (x < T_CX0) x = xl + ((T_CX0 - xl) >> sh << sh);
    if (x >= x1) return 1;
    int32_t wf = sf >> 6, wn = sn >> 6;                 /* (the scales, Q10: their products with t stay in 32 bits) */
    int32_t tstep = T_SDIV(4096 << 12, dx);             /* t a column, Q24 (t: 0 at the far end, 4096 at the near) */
    int32_t tq = T_MUL(x - fx, tstep), tpiece = tstep << sh;
    int32_t t = tq >> 12;
    int32_t a = T_MUL(t, wn) >> 12, b = T_MUL(4096 - t, wf) >> 12;
    int32_t u = a + b > 0 ? T_SDIV(T_MUL(tw, a) << 8, a + b) : 0;    /* (Q8) */
    fac_new = 1;
    for (; x < x1; x += step)
    {
        tq += tpiece;
        int32_t t2 = tq >> 12;
        int32_t a2 = T_MUL(t2, wn) >> 12, b2 = T_MUL(4096 - t2, wf) >> 12;
        int32_t u2 = a2 + b2 > 0 ? T_SDIV(T_MUL(tw, a2) << 8, a2 + b2) : u;
        int top = ft + (T_MUL(nt - ft, t) >> 12), bot = fy + (T_MUL(ny - fy, t) >> 12);
        int h = bot - top;
        if (h >= 1 && top < bottom && bot > 0)
        {
            int32_t uu = u < 0 ? 0 : u << 8, du = ((u2 - u) << 8) >> sh;     /* (16.16) */
            if (du < 0) du = 0;
            if (uu + T_MUL(du, step - 1) >= (tw << 16)) { du = 0; if (uu >= (tw << 16)) uu = (tw << 16) - 1; }   /* (never past its right edge) */
            int32_t dv = T_SDIV(th << 16, h), v = 0;
            int ys = top, ye = bot, xs = x, xz = x + step;
            if (ys < 0) { v = T_MUL(-ys, dv); ys = 0; }
            if (ye > bottom) ye = bottom;
            if (xs < T_CX0) { uu += T_MUL(du, T_CX0 - xs); xs = T_CX0; }
            if (xz > x1) xz = x1;
            if (xs < xz) T_SPAN(bottom, src, tw, uu, du, v, dv, xs, xz, ys, ye);
        }
        t = t2; u = u2;
    }
    return 1;
}
