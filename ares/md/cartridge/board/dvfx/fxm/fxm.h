/* port/fxm/fxm.h - the FPGA renderer's model (port/fxm/fxm.cpp), standalone: the host bench and the RTL bench */
#ifndef PORT_FXM_H
#define PORT_FXM_H
#include <stdint.h>
#include <vector>
#include "../fx.h"
enum { FXM_W = 320, FXM_H = 224, FXM_MAPN = 112 * 112 };
struct Fxm {
	/* what the FPGA holds */
	uint8_t bank[2][FXM_W * FXM_H];
	int cur;
	int clip_y0, clip_y1, world_h;
	uint8_t tab[64][256];
	int save_x[2], save_y[2], save_w[2], save_h[2];
	std::vector<uint8_t> save[2];
	uint32_t cel, pieces, map;
	int vx, vy, vhx, vhy, v16;
	uint16_t mapw[FXM_MAPN]; /* (FX-5) the FPGA's copy of dPiece (MAPW), in its SRAM */
	/* how it reads the PSRAM: a pointer to the byte at an address (the bytes after it follow in memory) */
	const uint8_t *(*src)(void *ctx, uint32_t addr);
	void *ctx;
	bool be;     /* the pack's byte order (the console's: big-endian) */
	bool map_be; /* the map's (dPiece) byte order */
	uint8_t *target; /* if set, draw into this 320 x 224 buffer instead of the banks (the RTL bench) */
};
void fxm_init(Fxm *m);
/* draw n words; only: if not 0, the ops (bit 1 << op) this instance runs - the others are stepped over */
int fxm_run(Fxm *m, const uint16_t *w, int n, uint64_t only = 0);
int fxm_len(const uint16_t *w); /* the words of the command at w */
#endif
