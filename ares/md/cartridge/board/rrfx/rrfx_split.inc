/* rrfx_split.inc - the second roadway where the road splits or two roads meet (Road Rash CD32X docs/23): the
   original projects both halves of a dual sample (the native port's project_road road[1]); this draws the other one's
   asphalt, its lane lines and its shoulders, after this side's ground and before this road.  One text for the three
   renderers, as rrfx_tunnel.inc (its T_ macros), and T_MARKS(bottom, entry, fxc, nxc, fy, ny, fl, nl, nsub) (the
   renderer's marks(): the entry's bytes 1-3 are a sample's marking and lanes).
   MAT.BIN + 5032: the windows (rr_export), + 5164 their samples. */

static int split_on[RRFX_SLICES];                       /* slice j has the second roadway */
static int32_t split_rx[RRFX_SLICES], split_ry[RRFX_SLICES];   /* its centre and height from this road's, world units */
static T_ADDR split_e[RRFX_SLICES];                     /* its sample's entry */

/* the second roadway across the view: in every window the view reaches, each sample's separation as the game keeps it
   (x_sep: road 1's centre from road 0's, the route's other_offset added), and its height from this road's, the rises'
   differences added from the view's first sample (project_road starts both roads at the camera's height) */
static void split_setup(T_ARG T_ADDR mat, T_ADDR route, uint32_t first, int n)
{
    int wins = (int)T_RD8(mat + 5032);
    T_ADDR ent = mat + 5164;
    for (int j = 0; j < n; j++) split_on[j] = 0;
    for (int w = 0; w < wins && w < 8; w++)
    {
        T_ADDR h = mat + 5036 + (T_ADDR)w * 16;
        uint32_t s0 = T_RD8(h) << 8 | T_RD8(h + 1), len = T_RD8(h + 2) << 8 | T_RD8(h + 3);
        int32_t off = (int16_t)(T_RD8(h + 10) << 8 | T_RD8(h + 11));
        T_ADDR e0 = ent;
        ent += len * 16;
        uint32_t k = s0 > first ? s0 : first, end = s0 + len < first + (uint32_t)n ? s0 + len : first + (uint32_t)n;
        int32_t ry = 0;
        for (; k < end; k++)
        {
            T_ADDR e = e0 + (k - s0) * 16;
            int j = (int)(k - first);
            split_on[j] = 1; split_e[j] = e; split_ry[j] = ry;
            split_rx[j] = (int32_t)(T_RD8(e + 12) << 24 | T_RD8(e + 13) << 16 | T_RD8(e + 14) << 8 | T_RD8(e + 15)) + off;
            ry += (int8_t)T_RD8(e + 4) - (int8_t)T_RD8(route + k * 8 + 1);
        }
    }
}

/* the second roadway's strip from slice fj (far) to nj (near): its shoulders' stripes, its asphalt, its lines */
static void split_strip(T_ARG int bottom, int fj, int nj, T_ADDR mat, int camh, uint32_t c_road, int nsub, int lines)
{
    int px[4], py[4], fe[2], ne[2], fo[2], no[2];
    if (!split_on[fj] || !split_on[nj]) return;
    T_ADDR fe_ = split_e[fj], ne_ = split_e[nj];
    int32_t fsc = T_SCALE(fj), nsc = T_SCALE(nj);
    int32_t fwx = T_WX(fj) + split_rx[fj], nwx = T_WX(nj) + split_rx[nj];
    int fy = clampx(T_MUL16(camh - T_WY(fj) - split_ry[fj], fsc) + RRFX_HORIZON);
    int ny = clampx(T_MUL16(camh - T_WY(nj) - split_ry[nj], nsc) + RRFX_HORIZON);
    if (ny <= fy || fy >= bottom || ny <= 0) return;
    for (int side = 0; side < 2; side++)
    {
        int32_t fw = side ? (int32_t)T_RD8(fe_ + 6) * 4 : -(int32_t)T_RD8(fe_ + 5) * 4;
        int32_t nw = side ? (int32_t)T_RD8(ne_ + 6) * 4 : -(int32_t)T_RD8(ne_ + 5) * 4;
        int32_t fsh = side ? (int32_t)T_RD8(fe_ + 8) : -(int32_t)T_RD8(fe_ + 7), nsh = side ? (int32_t)T_RD8(ne_ + 8) : -(int32_t)T_RD8(ne_ + 7);
        fe[side] = clampx(T_MUL16(fwx + fw, fsc) + 160); ne[side] = clampx(T_MUL16(nwx + nw, nsc) + 160);
        fo[side] = clampx(T_MUL16(fwx + fw + fsh, fsc) + 160); no[side] = clampx(T_MUL16(nwx + nw + nsh, nsc) + 160);
        uint32_t st = T_RD8(ne_ + 9 + (T_ADDR)side);
        if (st) tunnel_stripes(T_PASS bottom, fe[side], fy, fo[side], fy, ne[side], ny, no[side], ny, mat + 228 + (T_ADDR)st * 6);
    }
    px[0] = fe[0]; px[1] = fe[1]; px[2] = ne[1]; px[3] = ne[0];
    py[0] = py[1] = fy; py[2] = py[3] = ny;
    T_QUAD(bottom, px, py, c_road);
    if (lines)
        T_MARKS(bottom, ne_, clampx(T_MUL16(fwx, fsc) + 160), clampx(T_MUL16(nwx, nsc) + 160), fy, ny, T_MUL16(250, fsc), T_MUL16(250, nsc), nsub);
}
