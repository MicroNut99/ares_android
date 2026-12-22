/* rrfx_tunnel.inc - a tunnel's strip (Road Rash CD32X docs/23), the original's arch, walkways, backdrop and portal
   (0x0040dac0, 0x0044fcd0, 0x0040d420 as the native port states them) in flat colours.  One text for the three
   renderers: rrash/src/scene.c (the SH2), fpga/rrfx/model/rrfx.c (the core's definition), fpga/rrfx/fw/rrfx_fw.c (its
   firmware).  Each defines before including it:
     T_ARG / T_PASS   the first parameter(s) and argument(s) ("rrfx_t *f, " / "f, "; "const Clip *cl, " / "cl, "; "" / "")
     T_ADDR           an address in the course's data (uint32_t; the SH2's and the PC's: uintptr_t)
     T_RD8(a) T_RS16(a) T_MUL(a, b) (32 bits) T_MUL16(a, b) T_QUAD(bottom, px, py, c)
     T_SCALE(j) T_WX(j) T_WY(j) T_RY(j)   slice j
   and has cross[] (each slice's cross-section on the screen: x[2][4], y[2][4], ex[2], ry), W, and clampx().
   The sample's bytes: SCENE + 52 a sample (kind 3: x[0] the walkway's outer edge, h[0] its height, x[1] / x[2] the
   wall's foot and top, h[2] its height; side 0's colour 3 its entry in MAT.BIN's tunnel table); ROUTE + 8 a sample
   (bytes 2, 3: the road's half widths / 4).  MAT.BIN + 2404 the arch (8 longs), + 2436 the tunnel table. */

/* the arch's six points across slice j (the original's +0xb4..+0xe0): the walkway's outer edges at their heights, the
   walls up to arch 0 / arch 6, the ceiling at arch 2 / arch 4, arch 1 and arch 3 of the road's width across */
static void tunnel_points(T_ARG int j, T_ADDR sm, T_ADDR rs, T_ADDR mat, int camh, int *px, int *py)
{
    int32_t sc = T_SCALE(j), wx = T_WX(j), wy = T_WY(j);
    int32_t l = -(int32_t)T_RD8(rs + 2) * 4, r = (int32_t)T_RD8(rs + 3) * 4;
    int32_t a0 = (int32_t)(T_RD8(mat + 2404 + 2) << 8 | T_RD8(mat + 2404 + 3));
    int32_t a1 = (int32_t)(T_RD8(mat + 2408 + 2) << 8 | T_RD8(mat + 2408 + 3));
    int32_t a2 = (int32_t)(T_RD8(mat + 2412 + 2) << 8 | T_RD8(mat + 2412 + 3));
    int32_t a3 = (int32_t)(T_RD8(mat + 2416 + 2) << 8 | T_RD8(mat + 2416 + 3));
    int32_t a4 = (int32_t)(T_RD8(mat + 2420 + 2) << 8 | T_RD8(mat + 2420 + 3));
    int32_t a6 = (int32_t)(T_RD8(mat + 2428 + 2) << 8 | T_RD8(mat + 2428 + 3));
    (void)sm;
    px[0] = cross[j].x[0][0]; py[0] = cross[j].y[0][0];
    px[1] = cross[j].x[0][0]; py[1] = clampx(T_MUL16(camh - wy - a0, sc) + RRFX_HORIZON);
    px[2] = clampx(T_MUL16(wx + l + (T_MUL(a1, r - l) >> 8), sc) + 160); py[2] = clampx(T_MUL16(camh - wy - a2, sc) + RRFX_HORIZON);
    px[3] = clampx(T_MUL16(wx + l + (T_MUL(a3, r - l) >> 8), sc) + 160); py[3] = clampx(T_MUL16(camh - wy - a4, sc) + RRFX_HORIZON);
    px[4] = cross[j].x[1][0]; py[4] = clampx(T_MUL16(camh - wy - a6, sc) + RRFX_HORIZON);
    px[5] = cross[j].x[1][0]; py[5] = cross[j].y[1][0];
}

/* stripes across a piece: its far edge (fa -> fb) and near edge (na -> nb), each stripe from t0 to t1 (of 128) along
   them; e: u1, u2, three colours (as MAT.BIN's shoulders) */
static void tunnel_stripes(T_ARG int bottom, int fax, int fay, int fbx, int fby, int nax, int nay, int nbx, int nby, T_ADDR e)
{
    int px[4], py[4];
    int t[4] = { 0, (int)T_RD8(e), (int)T_RD8(e + 1), 128 };
    for (int k = 0; k < 3; k++)
    {
        uint32_t c = T_RD8(e + 2 + (T_ADDR)k);
        if (t[k + 1] <= t[k] || !c) continue;
        px[0] = fax + (T_MUL(fbx - fax, t[k]) >> 7); py[0] = fay + (T_MUL(fby - fay, t[k]) >> 7);
        px[1] = fax + (T_MUL(fbx - fax, t[k + 1]) >> 7); py[1] = fay + (T_MUL(fby - fay, t[k + 1]) >> 7);
        px[2] = nax + (T_MUL(nbx - nax, t[k + 1]) >> 7); py[2] = nay + (T_MUL(nby - nay, t[k + 1]) >> 7);
        px[3] = nax + (T_MUL(nbx - nax, t[k]) >> 7); py[3] = nay + (T_MUL(nby - nay, t[k]) >> 7);
        T_QUAD(bottom, px, py, c);
    }
}

/* the strip from slice fj (far) to nj (near), both tunnel samples: the walkways (their tops and curbs), the arch's six
   panels (walls, slopes, ceiling), the black behind it at the last slice, and at the mouth the portal: the mountain's
   face round the arch, and the arch's trim */
static void tunnel_strip(T_ARG int bottom, int fj, int nj, T_ADDR nsm, T_ADDR fsm, T_ADDR nrs, T_ADDR frs, T_ADDR mat,
                         int camh, int last, int mouth, int32_t near_depth)
{
    int F[6], Fy[6], N[6], Ny[6], px[4], py[4];
    T_ADDR e = mat + 2436 + (T_ADDR)T_RD8(nsm + 4 + 16 + 3) * 24;              /* side 0's colour 3: the entry */
    uint32_t c_ceil = T_RD8(e), c_slope = T_RD8(e + 1), c_wall = T_RD8(e + 2), c_top = T_RD8(e + 3), c_curb = T_RD8(e + 4);
    uint32_t c_trim = T_RD8(e + 5);
    int mountain = (int)T_RD8(e + 7) & 1;
    if (near_depth <= 0x3c) return;
    tunnel_points(T_PASS fj, fsm, frs, mat, camh, F, Fy);
    tunnel_points(T_PASS nj, nsm, nrs, mat, camh, N, Ny);
    for (int side = 0; side < 2; side++)                        /* the walkways: the top, then the curb down to the road */
    {
        int fex = cross[fj].ex[side], nex = cross[nj].ex[side];
        int fo = side ? F[5] : F[0], no = side ? N[5] : N[0], fc = side ? Fy[5] : Fy[0], nc = side ? Ny[5] : Ny[0];
        if (c_top) { px[0] = fex; py[0] = fc; px[1] = fo; py[1] = fc; px[2] = no; py[2] = nc; px[3] = nex; py[3] = nc; T_QUAD(bottom, px, py, c_top); }
        if (c_curb && (side ? nex >= fex : nex <= fex))
        { px[0] = fex; py[0] = fc; px[1] = fex; py[1] = cross[fj].ry; px[2] = nex; py[2] = cross[nj].ry; px[3] = nex; py[3] = nc; T_QUAD(bottom, px, py, c_curb); }
    }
    if (near_depth <= 0x3f) return;
    if (last)                                                   /* behind the arch at the last slice: black (0x0044fcd0) */
    { px[0] = F[0]; py[0] = Fy[3]; px[1] = F[5]; py[1] = Fy[3]; px[2] = F[5]; py[2] = cross[nj].ry; px[3] = F[0]; py[3] = cross[nj].ry; T_QUAD(bottom, px, py, 253); }
    if (F[0] > N[0] && F[1] >= 0 && c_wall)                     /* the left wall: its stripes up from the walkway (the railing) */
        tunnel_stripes(T_PASS bottom, F[0], Fy[0], F[1], Fy[1], N[0], Ny[0], N[1], Ny[1], e + 8);
    if (F[2] > 0 && Fy[1] + 1 > 0 && c_slope)                   /* the left slope */
    { px[0] = F[1]; py[0] = Fy[1]; px[1] = F[2]; py[1] = Fy[2]; px[2] = N[2]; py[2] = Ny[2]; px[3] = N[1]; py[3] = Ny[1]; T_QUAD(bottom, px, py, c_slope); }
    if (Fy[2] > Ny[2] && Fy[2] > 0 && c_ceil)                   /* the ceiling: two halves, each in from its slope (the lamps) */
    {
        int fm = (F[2] + F[3]) >> 1, fmy = (Fy[2] + Fy[3]) >> 1, nm = (N[2] + N[3]) >> 1, nmy = (Ny[2] + Ny[3]) >> 1;
        tunnel_stripes(T_PASS bottom, F[2], Fy[2], fm, fmy, N[2], Ny[2], nm, nmy, e + 13);
        tunnel_stripes(T_PASS bottom, F[3], Fy[3], fm, fmy, N[3], Ny[3], nm, nmy, e + 13);
    }
    if (F[3] < W && Fy[4] > 0 && c_slope)                       /* the right slope */
    { px[0] = F[3]; py[0] = Fy[3]; px[1] = F[4]; py[1] = Fy[4]; px[2] = N[4]; py[2] = Ny[4]; px[3] = N[3]; py[3] = Ny[3]; T_QUAD(bottom, px, py, c_slope); }
    if (N[5] > F[5] && F[5] < W && c_wall)                      /* the right wall */
        tunnel_stripes(T_PASS bottom, F[5], Fy[5], F[4], Fy[4], N[5], Ny[5], N[4], Ny[4], e + 8);
    if (!mouth) return;
    /* the portal (0x0040d420): the mountain's face between its outline E and the opening B, then the trim from B to
       the arch.  B: the arch lifted a quarter of its wall's height, its feet on the road's row; E: the wall's foot and
       top on the mountain's side, the open side's point half a lane past its walkway at the ceiling's height */
    {
        int row = cross[nj].ry, lift = row - Ny[1], d = (lift + ((lift >> 31) & 3)) >> 2;
        int Bx[6], By[6], Ex[6], Ey[6];
        int32_t half = T_MUL16(250, T_SCALE(nj)) / 2;
        int fx_, fy_;                                           /* the open side's point */
        int32_t f0 = (int32_t)(T_RD8(mat + 2408 + 2) << 8 | T_RD8(mat + 2408 + 3)), f1 = (int32_t)(T_RD8(mat + 2416 + 2) << 8 | T_RD8(mat + 2416 + 3));
        uint32_t c_face = T_RD8(nsm + 4 + (T_ADDR)mountain * 20 + 16 + 2);
        if (mountain) { fx_ = N[0] - half; fy_ = Ny[2]; } else { fx_ = N[5] + half; fy_ = Ny[3]; }
        Bx[0] = N[0] - d; By[0] = row; Bx[1] = Bx[0]; By[1] = Ny[1]; Bx[2] = N[2]; By[2] = Ny[2] - d;
        Bx[3] = N[3]; By[3] = Ny[3] - d; Bx[4] = N[5] + d; By[4] = Ny[4]; Bx[5] = Bx[4]; By[5] = row;
        if (!mountain)
        {
            Ex[0] = cross[nj].x[0][1]; Ey[0] = cross[nj].y[0][1]; Ex[1] = cross[nj].x[0][2]; Ey[1] = cross[nj].y[0][2];
            Ex[5] = cross[nj].x[1][1]; Ey[5] = cross[nj].y[1][1];
            Ex[4] = fx_; Ey[4] = fy_ + ((fy_ - Ey[5] + (((fy_ - Ey[5]) >> 31) & 3)) >> 2);
            Ex[2] = Ex[1] + (T_MUL(fx_ - Ex[1], f0) >> 8); Ey[2] = Ey[1] + (T_MUL(fy_ - Ey[1], f0) >> 8);
            Ex[3] = Ex[1] + (T_MUL(fx_ - Ex[1], f1) >> 8); Ey[3] = Ey[1] + (T_MUL(Ey[4] - Ey[1], f1) >> 8);
        }
        else
        {
            Ex[5] = cross[nj].x[1][1]; Ey[5] = cross[nj].y[1][1]; Ex[4] = cross[nj].x[1][2]; Ey[4] = cross[nj].y[1][2];
            Ex[0] = cross[nj].x[0][1]; Ey[0] = cross[nj].y[0][1];
            Ex[1] = fx_; Ey[1] = fy_ + ((fy_ - Ey[0] + (((fy_ - Ey[0]) >> 31) & 3)) >> 2);
            Ex[3] = fx_ + (T_MUL(Ex[4] - fx_, f1) >> 8); Ey[3] = fy_ + (T_MUL(Ey[4] - fy_, f1) >> 8);
            Ex[2] = fx_ + (T_MUL(Ex[4] - fx_, f0) >> 8); Ey[2] = Ey[1] + (T_MUL(Ey[4] - Ey[1], f0) >> 8);
        }
        px[0] = Ex[0] - 2; py[0] = Ey[0]; px[3] = Bx[0]; py[3] = By[0];
        for (int k = 0; k < 5; k++)                             /* the face */
        {
            px[1] = Ex[k + 1]; py[1] = Ey[k + 1]; px[2] = Bx[k + 1]; py[2] = By[k + 1];
            if (c_face) T_QUAD(bottom, px, py, c_face);
            px[0] = px[1]; py[0] = py[1]; px[3] = px[2]; py[3] = py[2];
        }
        px[0] = Bx[0] - 1; py[0] = By[0]; px[3] = N[0] + 1; py[3] = row;
        for (int k = 0; k < 5; k++)                             /* the trim */
        {
            px[1] = Bx[k + 1]; py[1] = By[k + 1]; px[2] = N[k + 1]; py[2] = k == 4 ? row : Ny[k + 1];
            if (c_trim) T_QUAD(bottom, px, py, c_trim);
            px[0] = px[1]; py[0] = py[1]; px[3] = px[2]; py[3] = py[2];
        }
    }
}
