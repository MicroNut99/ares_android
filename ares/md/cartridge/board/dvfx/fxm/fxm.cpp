/* port/fxm/fxm.cpp - FX-2/FX-3: the FPGA renderer's definition, as C, standalone (no game headers), so the host
 * bench (port/fxmodel_host.cpp) and the RTL's Verilator bench (fpga/sim) run the same code.
 *
 * It draws port/fx.h's command words and nothing else: what it may use is only what the FPGA will have - the
 * two picture banks, the clip registers, the 64 table slots, the two cursor buffers, the font, and the PSRAM
 * (Fxm::src). Each command follows the reference function named beside it (render32x.cpp / ui32x.cpp), pixel for
 * pixel; the RTL follows this file. */
#include "fxm.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint8_t BYTE;
typedef uint16_t WORD;
#include "../font5.h"

enum { W = FXM_W, H = FXM_H };
static Fxm *M;
#define sgCur (M->cur)
#define sgClipY0 (M->clip_y0)
#define sgClipY1 (M->clip_y1)
#define sgWorldH (M->world_h)
#define sgTab (M->tab)
#define sgSaveX (M->save_x)
#define sgSaveY (M->save_y)
#define sgSaveW (M->save_w)
#define sgSaveH (M->save_h)
#define sgSave (M->save)
#define sgCelBase (M->cel)
#define sgPieces (M->pieces)
#define sgMap (M->map)
#define sgVX (M->vx)
#define sgVY (M->vy)
#define sgVHX (M->vhx)
#define sgVHY (M->vhy)
#define sgV16 (M->v16)
#define CURBANK (M->target ? M->target : M->bank[M->cur])
/* the layout constants of the game (defs.h, render32x.h) */
#define SCREEN_Y 160
#define PANEL_TOP 352
#define VIEWPORT_HEIGHT 352
#define R32X_VIEW_H 160
#define MAXDUNY 112
#define FX_NOSLOT 0xFF
static uint32_t rd32(const BYTE *p, int i) { p += 4 * i; return M->be ? (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3] : (uint32_t)p[3] << 24 | p[2] << 16 | p[1] << 8 | p[0]; }
static WORD rd16(const BYTE *p, int i, bool be) { p += 2 * i; return be ? (WORD)(p[0] << 8 | p[1]) : (WORD)(p[1] << 8 | p[0]); }
#define FILE_DW(p, i) rd32((const BYTE *)(p), (i))
#define FILE_W(p, i) rd16((const BYTE *)(p), (i), M->be)
static const BYTE *src(uint32_t a)
{
	const BYTE *p = M->src(M->ctx, a);
	if (p == NULL) {
		fprintf(stderr, "fxm: address %08x outside the PSRAM image\n", a);
		abort();
	}
	return p;
}
void fxm_init(Fxm *m)
{
	memset(m->bank, 0, sizeof(m->bank));
	memset(m->mapw, 0, sizeof(m->mapw)); /* (the RTL: the SRAM is not cleared; MAPW sends the whole map first) */
	m->cur = 0;
	m->clip_y0 = 0, m->clip_y1 = H, m->world_h = R32X_VIEW_H;
	for (int b = 0; b < 2; b++) {
		m->save_x[b] = m->save_y[b] = m->save_w[b] = m->save_h[b] = 0;
		m->save[b].clear();
	}
}
static inline BYTE lut(int slot, BYTE v) { return slot == FX_NOSLOT ? v : sgTab[slot][v]; }
static inline void put(int x, int y, BYTE c) /* ui32x.cpp put */
{
	if ((unsigned)x < W && y >= sgClipY0 && y < sgClipY1)
		CURBANK[y * W + x] = c;
}
static int uiy(int by, bool full) /* ui32x.cpp ui32x_y */
{
	int sy = by - SCREEN_Y;
	if (full)
		return (sy >> 1) - 8;
	if (sy >= PANEL_TOP)
		return R32X_VIEW_H + ((sy - PANEL_TOP) >> 1);
	int n = sy * R32X_VIEW_H;
	return n >= 0 ? n / VIEWPORT_HEIGHT : -((-n + VIEWPORT_HEIGHT - 1) / VIEWPORT_HEIGHT);
}

/* render32x.cpp draw_frame */
static void sprite(int hx, int hy, const BYTE *fr, int slot1, int slot, bool checker)
{
	BYTE *v = CURBANK;
	int w = fr[0], h = fr[1];
	if (w == 0 || hx >= W || hx + w <= 0 || hy - h + 1 >= sgWorldH || hy < 0)
		return;
	const BYTE *s = fr + 2;
	int x = 0, y = 0;
	for (;;) {
		BYTE c = *s++;
		if (c == 0)
			break;
		if (c < 0x80) {
			x += c;
			while (x >= w) {
				x -= w;
				y++;
			}
			continue;
		}
		int n = (c & 0x3F) + 1;
		bool fill = c >= 0xC0;
		BYTE fv = fill ? *s++ : 0;
		for (int k = 0; k < n; k++) {
			BYTE p = fill ? fv : *s++;
			int px = hx + x, py = hy - y;
			if ((unsigned)px < W && (unsigned)py < (unsigned)sgWorldH && (!checker || ((px + py) & 1) == 0))
				v[py * W + px] = lut(slot, lut(slot1, p)); /* the translation, then the light */
			if (++x == w) {
				x = 0;
				y++;
			}
		}
		if (y >= h)
			break;
	}
}
/* render32x.cpp draw_outline */
static void outline(int hx, int hy, const BYTE *fr, BYTE col)
{
	BYTE *v = CURBANK;
	int w = fr[0], h = fr[1];
	if (w == 0 || hx - 1 >= W || hx + w + 1 <= 0 || hy - h >= sgWorldH || hy + 1 < 0)
		return;
	const BYTE *s = fr + 2;
	int x = 0, y = 0;
	static const int dx[4] = { -1, 1, 0, 0 }, dy[4] = { 0, 0, -1, 1 };
	for (;;) {
		BYTE c = *s++;
		if (c == 0)
			break;
		if (c < 0x80) {
			x += c;
			while (x >= w) {
				x -= w;
				y++;
			}
			continue;
		}
		int n = (c & 0x3F) + 1;
		bool fill = c >= 0xC0;
		if (fill)
			s++;
		for (int k = 0; k < n; k++) {
			if (!fill)
				s++;
			for (int d = 0; d < 4; d++) {
				int px = hx + x + dx[d], py = hy - y + dy[d];
				if ((unsigned)px < W && (unsigned)py < (unsigned)sgWorldH)
					v[py * W + px] = col;
			}
			if (++x == w) {
				x = 0;
				y++;
			}
		}
		if (y >= h)
			break;
	}
}
/* render32x.cpp mask_ok / draw_micro (its fast path draws the same pixels) */
static inline bool mask_ok(int mode, int x, int r, int px, int py)
{
	if (mode == 0)
		return true;
	bool chk = ((px + py) & 1) == 0;
	if (mode == 1)
		return chk;
	if (r < 8)
		return true;
	int t = 15 - r, cnt = 2 * t + 2;
	if (mode == 2)
		return x >= 16 - cnt || chk;
	return x < cnt || chk;
}
static void micro(int hx, int hy, const BYTE *fr, int slot, bool black, int mode)
{
	BYTE *v = CURBANK;
	if (hx >= W || hx + 16 <= 0 || hy - 15 >= sgWorldH || hy < 0)
		return;
	const BYTE *s = fr + 2;
	int x = 0, r = 0;
#define MPUT(p)                                                                                          \
	do {                                                                                                 \
		int px = hx + x, py = hy - r;                                                                    \
		if ((unsigned)px < W && (unsigned)py < (unsigned)sgWorldH && mask_ok(mode, x, r, px, py)) \
			v[py * W + px] = black ? 0 : lut(slot, p);                                                   \
	} while (0)
	if (fr[0] == 0) {
		for (r = 0; r < 16; r++)
			for (x = 0; x < 16; x++) {
				BYTE p = *s++;
				MPUT(p);
			}
		return;
	}
	for (;;) {
		BYTE c = *s++;
		if (c == 0)
			break;
		if (c < 0x80) {
			x += c;
			while (x >= 16) {
				x -= 16;
				r++;
			}
			continue;
		}
		int n = (c & 0x3F) + 1;
		bool fill = c >= 0xC0;
		BYTE fv = fill ? *s++ : 0;
		for (int k = 0; k < n; k++) {
			BYTE p = fill ? fv : *s++;
			MPUT(p);
			if (++x == 16) {
				x = 0;
				r++;
			}
		}
		if (r >= 16)
			break;
	}
#undef MPUT
}
/* render32x.cpp black_tile */
static void black(int hx, int hy)
{
	for (int r = 0; r < 16; r++) {
		int half = r < 8 ? r + 1 : 16 - r;
		for (int x = 16 - 2 * half; x < 16 + 2 * half; x++) {
			int px = hx + x, py = hy - r;
			if ((unsigned)px < W && (unsigned)py < (unsigned)sgWorldH)
				CURBANK[py * W + px] = 0;
		}
	}
}
/* ui32x.cpp blit */
static void uiblit(int x0, int by, bool full, const BYTE *p, uint32_t len, int mode, int slot, BYTE col, int rowLo,
    int rowHi, int colLo, int colHi, bool zeroT)
{
	const BYTE *end = p + len;
	int w = *p++;
	if (w == 0) {
		w = p[0] | p[1] << 8;
		p += 2;
	}
	int h = *p++;
	if (w == 0 || h == 0)
		return;
	int hx = 0, hr = 0, ty = uiy(by, full);
	bool rowOn = rowLo <= 1 && rowHi > 0;
	while (p < end) {
		BYTE c = *p++;
		if (c == 0)
			break;
		int n;
		bool fill = false, copy = false;
		if (c < 0x80) {
			n = c;
		} else {
			n = (c & 0x3F) + 1;
			fill = c >= 0xC0;
			copy = !fill;
		}
		BYTE fv = fill ? *p++ : 0;
		for (int k = 0; k < n; k++) {
			if (fill || copy) {
				BYTE v = fill ? fv : *p++;
				int sc = 2 * hx;
				if (rowOn && sc + 1 >= colLo && sc < colHi && (v != 0 || !zeroT)) {
					int x = x0 + hx;
					switch (mode) {
					case 0: put(x, ty, v); break;
					case 1: put(x, ty, lut(slot, v)); break;
					case 2:
						if (((x + ty) & 1) == 0)
							put(x, ty, lut(slot, v));
						break;
					case 3:
						put(x - 1, ty, col);
						put(x + 1, ty, col);
						put(x, ty - 1, col);
						put(x, ty + 1, col);
						break;
					}
				}
			}
			if (++hx == w) {
				hx = 0;
				hr++;
				int s = 2 * hr;
				rowOn = s + 1 >= rowLo && s < rowHi;
				int s2 = s < rowLo ? rowLo : s;
				ty = uiy(by - s2, full);
			}
		}
		if (hr >= h)
			break;
	}
}

int fxm_len(const uint16_t *w)
{
	int o = w[0] >> 8;
	switch (o) {
	case FXO_FRAME: case FXO_CLEARALL: case FXO_RESTORE: case FXO_FORGET: case FXO_CYCLE: return 1;
	case FXO_SETCLIP: case FXO_PIXEL: return 4;
	case FXO_FILL: case FXO_SPRITE: case FXO_OUTLINE: return 6;
	case FXO_DARKEN: case FXO_CHAR: case FXO_SAVE: case FXO_VIEW: case FXO_SETMAP: return 5;
	case FXO_COPY: case FXO_REMAP: return 7;
	case FXO_MICRO: case FXO_BLACK: case FXO_SETCEL: return 3;
	case FXO_UIBLIT: return 13;
	case FXO_TABLE: return 130;
	case FXO_TILE: return 4 + __builtin_popcount(w[3]);
	case FXO_MAPW: return 3 + w[2];
	case FXO_CELL: return 3 + (w[2] + 1) / 2;
	}
	fprintf(stderr, "fxm: bad op %d\n", o);
	abort();
}
int fxm_run(Fxm *m, const uint16_t *wd, int n, uint64_t only)
{
	M = m;
	int i = 0;
	auto S = [&]() { return (int)(int16_t)wd[i++]; };
	auto U = [&]() { return (int)wd[i++]; };
	auto A = [&]() { uint32_t a = (uint32_t)wd[i] << 16 | wd[i + 1]; i += 2; return a; };
	while (i < n) {
		int o = wd[i] >> 8, fl = wd[i] & 0xFF;
		if (only && !(only >> o & 1ULL)) { /* not this instance's op: step over it */
			i += fxm_len(wd + i);
			continue;
		}
		i++;
		BYTE *v = CURBANK;
		switch (o) {
		case FXO_FRAME: sgCur ^= 1; break;
		case FXO_CLEARALL: memset(M->bank, 0, sizeof(M->bank)); if (M->target) memset(M->target, 0, W * H); break;
		case FXO_SETCLIP: sgClipY0 = S(); sgClipY1 = S(); sgWorldH = S(); break;
		case FXO_FILL: {
			int x0 = S(), y0 = S(), x1 = S(), y1 = S(), c = U();
			for (int y = y0; y < y1; y++)
				for (int x = x0; x < x1; x++)
					if (fl & 1)
						v[y * W + x] = c; /* render32x.cpp: the world's clear (always inside the picture) */
					else
						put(x, y, c);
			break;
		}
		case FXO_DARKEN: {
			int x0 = S(), y0 = S(), x1 = S(), y1 = S();
			for (int y = y0; y < y1; y++)
				for (int x = x0 + (y & 1); x < x1; x += 2)
					put(x, y, 0);
			break;
		}
		case FXO_PIXEL: { int x = S(), y = S(), c = U(); put(x, y, c); break; }
		case FXO_COPY: {
			int sx = S(), sy = S(), dx = S(), dy = S(), w = S(), h = S();
			for (int y = 0; y < h; y++)
				for (int x = 0; x < w; x++)
					if ((unsigned)(sx + x) < W && (unsigned)(sy + y) < H)
						put(dx + x, dy + y, v[(sy + y) * W + sx + x]);
			break;
		}
		case FXO_REMAP: {
			int x0 = S(), y0 = S(), x1 = S(), y1 = S(), slot = U(), mn = U();
			for (int y = y0; y < y1; y++)
				for (int x = x0; x < x1; x++)
					if ((unsigned)x < W && (unsigned)y < H && v[y * W + x] >= mn)
						v[y * W + x] = lut(slot, v[y * W + x]);
			break;
		}
		case FXO_MICRO: {
			int c = U(), xy = U(), n = c & 0xFFF, hx = ((c >> 12 & 1) << 8 | xy >> 8) - 16, hy = xy & 0xFF, li = fl >> 3 & 15;
			const BYTE *cel = src(sgCelBase);
			micro(hx, hy, cel + FILE_DW(cel, n), li ? li : FX_NOSLOT, fl & 4, fl & 3); /* the frame table read from the PSRAM */
			break;
		}
		case FXO_TILE: {
			int hx = S(), hy = S(), mask = U(), li = fl >> 3 & 15;
			const BYTE *cel = src(sgCelBase);
			for (int k = 0; k < 16; k++)
				if (mask & (1 << k)) {
					int pc = U();
					micro(hx + (k & 1) * 16, hy - (k >> 1) * 16, cel + FILE_DW(cel, pc & 0xFFF), li ? li : FX_NOSLOT, fl & 4, pc >> 12 & 3);
				}
			break;
		}
		case FXO_SETCEL: sgCelBase = A(); break;
		case FXO_SETMAP: sgPieces = A(); sgMap = A(); break;
		case FXO_MAPW: {
			int a = U(), n = U();
			for (int k = 0; k < n; k++, a++) {
				int d = U();
				if (a < FXM_MAPN)
					M->mapw[a] = (uint16_t)d; /* (the RTL: past the map is SRAM no picture uses) */
			}
			break;
		}
		case FXO_VIEW: sgV16 = fl & 1; sgVX = S(); sgVY = S(); sgVHX = S(); sgVHY = S(); break;
		case FXO_CELL: { /* render32x.cpp draw_tile_micros, from the level's tables, n cells along a row */
			int c0 = U(), n = U(), x0 = c0 / MAXDUNY, y0 = c0 % MAXDUNY;
			int count = (fl & 3) == 0 ? 10 : (fl & 3) == 1 ? 12 : 16, blocks = sgV16 ? 16 : 10;
			const BYTE *cel = src(sgCelBase);
			int word = 0;
			for (int k = 0; k < n; k++) {
				if ((k & 1) == 0)
					word = U();
				int b = (k & 1) ? word >> 8 : word & 0xFF;
				int x = x0 + k, y = y0 - k, dx = x - sgVX, dy = y - sgVY;
				int hx = sgVHX + 16 * (dx - dy), hy = sgVHY + 8 * (dx + dy), li = b & 15;
				bool black = b & 0x10, trans = b & 0x20;
				int mi = x * MAXDUNY + y;
				if (mi < 0 || mi >= FXM_MAPN) { /* the RTL would read SRAM nothing wrote: the emitter must never send it */
					fprintf(stderr, "fxm: CELL outside the map (%d, %d)\n", x, y);
					abort();
				}
				int lv = M->mapw[mi];
				const BYTE *pp = src(sgPieces) + 2 * blocks * (lv - 1);
				for (int i = 0; i < count; i++) {
					WORD e = FILE_W(pp, (i & 1) + blocks - 2 - (i & 0xE)); /* past the list as the reference reads it */
					if (e == 0)
						continue;
					int mode = 0;
					if (trans)
						mode = i >= 2 ? 1 : i == 0 ? ((b & 0x40) ? 2 : 0) : ((b & 0x80) ? 3 : 0);
					micro(hx + (i & 1) * 16, hy - (i >> 1) * 16, cel + FILE_DW(cel, e & 0xFFF), black ? FX_NOSLOT : li ? li : FX_NOSLOT, black, mode);
				}
			}
			break;
		}
		case FXO_CYCLE: /* lighting.cpp lighting_color_cycling */
			for (int j = 0; j < fl; j++) {
				BYTE c = sgTab[j][1];
				memmove(&sgTab[j][1], &sgTab[j][2], 30);
				sgTab[j][31] = c;
			}
			break;
		case FXO_SPRITE: { int hx = S(), hy = S(); uint32_t a = A(); int sl = U(); sprite(hx, hy, src(a), sl >> 8, sl & 0xFF, fl & 1); break; }
		case FXO_OUTLINE: { int hx = S(), hy = S(); uint32_t a = A(); int c = U(); outline(hx, hy, src(a), c); break; }
		case FXO_BLACK: { int hx = S(), hy = S(); black(hx, hy); break; }
		case FXO_UIBLIT: {
			int x0 = S(), by = S();
			uint32_t a = A(), len = A();
			int slot = U(), c = U(), rl = S(), rh = S(), cl = S(), ch = S();
			uiblit(x0, by, fl & 8, src(a), len, fl & 3, slot, c, rl, rh == 0x7FFF ? 0x7FFFFFFF : rh, cl, ch == 0x7FFF ? 0x7FFFFFFF : ch, fl & 4);
			break;
		}
		case FXO_CHAR: { /* ui32x.cpp ui32x_char */
			int x = S(), y = S(), g = U(), ink = U();
			const BYTE *gl = font5[g];
			for (int r = 0; r < 5; r++)
				for (int c = 0; c < gl[0]; c++)
					if (gl[1 + r] & (1 << c))
						put(x + c, y - 4 + r, ink);
			break;
		}
		case FXO_SAVE: { /* ui32x.cpp ui32x_save_rect */
			int b = sgCur;
			sgSaveX[b] = S(), sgSaveY[b] = S(), sgSaveW[b] = S(), sgSaveH[b] = S();
			sgSave[b].assign(sgSaveW[b] * sgSaveH[b], 0);
			for (int y = 0; y < sgSaveH[b]; y++)
				for (int x = 0; x < sgSaveW[b]; x++) {
					int px = sgSaveX[b] + x, py = sgSaveY[b] + y;
					sgSave[b][y * sgSaveW[b] + x] = ((unsigned)px < W && (unsigned)py < H) ? v[py * W + px] : 0;
				}
			break;
		}
		case FXO_RESTORE: { /* ui32x.cpp ui32x_restore_rect */
			int b = sgCur;
			for (int y = 0; y < sgSaveH[b]; y++)
				for (int x = 0; x < sgSaveW[b]; x++)
					put(sgSaveX[b] + x, sgSaveY[b] + y, sgSave[b][y * sgSaveW[b] + x]);
			sgSaveW[b] = sgSaveH[b] = 0;
			break;
		}
		case FXO_FORGET: sgSaveW[0] = sgSaveH[0] = sgSaveW[1] = sgSaveH[1] = 0; break;
		case FXO_TABLE: {
			int s = U();
			for (int k = 0; k < 128; k++) {
				sgTab[s][2 * k] = wd[i] & 0xFF;
				sgTab[s][2 * k + 1] = wd[i] >> 8;
				i++;
			}
			break;
		}
		default:
			fprintf(stderr, "fxm: bad op %d at word %d\n", o, i - 1);
			abort();
		}
	}
	return i;
}
