/* m92h_replay <cart.32X> <m92_last_play.rec> <out prefix> [from to [every]] - plays back what ares recorded (its m92 model,
   v1.18: m92_last_play.rec beside ares - every frame's pad words and DIP switches, every poke, every reset) on the board
   library alone, from the same cart file: the same game frame for frame. Writes a PPM of each frame from..to (every n-th)
   and <out>frames.txt: each frame's picture hash and how many sprite-list entries the game used. */
#include "m92host.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
static std::vector<uint8_t> rd(const char *n) { std::vector<uint8_t> c; FILE *f = fopen(n, "rb"); if (!f) return c; int ch; while ((ch = fgetc(f)) != EOF) c.push_back((uint8_t)ch); fclose(f); return c; }
int main(int argc, char **argv)
{
	if (argc < 4) { fprintf(stderr, "m92h_replay <cart.32X> <play.rec> <out prefix> [from to [every]]\n"); return 1; }
	std::vector<uint8_t> c = rd(argv[1]), r = rd(argv[2]);
	if (r.size() < 12 || memcmp(r.data(), "M92REC1", 7)) { fprintf(stderr, "not a recording\n"); return 1; }
	const int board = r[8] | r[9] << 8;
	if (m92h_init(c.data(), (uint32_t)c.size(), board)) { fprintf(stderr, "the cart file does not start\n"); return 1; }
	const long from = argc > 5 ? atol(argv[4]) : -1, to = argc > 5 ? atol(argv[5]) : -1, every = argc > 6 ? atol(argv[6]) : 1;
	char nm[600]; snprintf(nm, sizeof nm, "%sframes.txt", argv[3]); FILE *t = fopen(nm, "w");
	long f = 0, pokes = 0, resets = 0;
	for (size_t p = 12; p < r.size(); ) {
		if (r[p] == 'F' && p + 9 <= r.size()) {
			m92h_inputs((uint16_t)(r[p + 1] | r[p + 2] << 8), (uint16_t)(r[p + 3] | r[p + 4] << 8), (uint32_t)(r[p + 5] | r[p + 6] << 8 | r[p + 7] << 16));
			m92h_frame(); f++; while (m92h_sndcmd() >= 0) { }
			const uint16_t *px = m92h_picture(); uint32_t h = 0; for (int k = 0; k < 320 * 240; k++) h = h * 31 + px[k];
			if (t) fprintf(t, "%ld %08x pad %03x\n", f, h, r[p + 1] | r[p + 2] << 8);
			if (f >= from && f <= to && (f - from) % every == 0) {
				snprintf(nm, sizeof nm, "%s%07ld.ppm", argv[3], f); FILE *o = fopen(nm, "wb");
				if (o) { fprintf(o, "P6 320 240 255\n"); for (int k = 0; k < 320 * 240; k++) { uint8_t q[3] = { (uint8_t)((px[k] & 31) << 3), (uint8_t)((px[k] >> 5 & 31) << 3), (uint8_t)((px[k] >> 10 & 31) << 3) }; fwrite(q, 1, 3, o); } fclose(o); }
			}
			p += 9;
		} else if (r[p] == 'P' && p + 5 <= r.size()) { m92h_poke((uint32_t)(r[p + 1] | r[p + 2] << 8 | r[p + 3] << 16), r[p + 4]); pokes++; p += 5; }
		else if (r[p] == 'R') { m92h_reset(); resets++; p++; }
		else { fprintf(stderr, "a bad record at %zu\n", p); break; }
	}
	if (t) fclose(t);
	printf("%ld frames, %ld pokes, %ld resets (board %d)\n", f, pokes, resets, board);
	return 0;
}
