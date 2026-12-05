/* m92h_test <cart.32X> <board> <frames> <out prefix> [every] - runs the library alone: a PPM every <every> frames (300),
   the sound commands counted; a coin at frame 600, start at 700, then right + fire (button 1) held. */
#include "m92host.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>
int main(int argc, char **argv)
{
	if (argc < 5) { fprintf(stderr, "usage\n"); return 1; }
	FILE *f = fopen(argv[1], "rb"); if (!f) return 1;
	std::vector<uint8_t> c; int ch; while ((ch = fgetc(f)) != EOF) c.push_back((uint8_t)ch); fclose(f);
	int r = m92h_init(c.data(), (uint32_t)c.size(), atoi(argv[2])); if (r) { fprintf(stderr, "init %d\n", r); return 1; }
	const int n = atoi(argv[3]), every = argc > 5 ? atoi(argv[5]) : 300; long ns = 0;
	for (int i = 1; i <= n; i++) {
		uint16_t p1 = 0;
		if (i >= 600 && i < 606) p1 |= 1 << 11;
		if (i >= 700 && i < 706) p1 |= 1 << 10;
		if (i >= 800) { p1 |= 1; if ((i / 4) & 1) p1 |= 1 << 4; }
		m92h_inputs(p1, 0, 0);
		m92h_frame();
		int s; while ((s = m92h_sndcmd()) >= 0) { if (ns < 12) printf("frame %d: sound command 0x%02x\n", i, s); ns++; }
		if (i % every == 0) {
			char nm[512]; snprintf(nm, sizeof nm, "%s%05d.ppm", argv[4], i);
			FILE *o = fopen(nm, "wb"); fprintf(o, "P6 320 240 255\n");
			const uint16_t *p = m92h_picture();
			for (int k = 0; k < 320 * 240; k++) { uint8_t px[3] = { (uint8_t)((p[k] & 31) << 3), (uint8_t)((p[k] >> 5 & 31) << 3), (uint8_t)((p[k] >> 10 & 31) << 3) }; fwrite(px, 1, 3, o); }
			fclose(o);
		}
	}
	printf("%ld sound commands; RAM 0xE9DAC = %d\n", ns, m92h_peek(0xE9DAC));
	return 0;
}
