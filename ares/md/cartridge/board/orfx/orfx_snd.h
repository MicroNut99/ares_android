/* orfx_snd.h - kit 16 (kit 15 built wrong): OutRun's FM effects (the start signals, the checkpoint chime, the beeps, the coin) from the FPGA.
 *
 * The arcade plays them on its YM2151; the Sega CD's PCM chip did here, so without a Sega CD they were missing. The core
 * plays them from the second PSRAM through the cart's sound (krikzz's DAC, 44,100 Hz, 16-bit stereo), added to MD+'s music.
 *
 * The bank (tools/or_sdpack.py, from the owner's ROMs: tools/sfx_render) at cart 0x950000: a table of four words an
 * effect - its first frame's place in the PSRAM (a byte address, high word, low word; a multiple of 4), its frames (high,
 * low) - effect n at 0x950000 + 8n, n = 1-6; then the frames: left, right, 16-bit signed big-endian.
 * A command is one console read of 0x3D3A00 + 2c: c bits 2-0 the effect (0 nothing, 7 all stop), bits 7-3 the volume
 * (16 = as it is, 31 = nearly twice). Four voices, taken in turn. Status word 19 (0x3D3026): 0xB in bits 15-12
 * (0xA: kit 15, whose sounds are wrong), the voices
 * playing in 11-8, the commands taken in 7-0; status word 2's bit 11: kit 15.
 *
 * This is the definition: rtl/orfx_snd.sv gives the same samples (sim/). MIT licence. */
#ifndef ORFX_SND_H
#define ORFX_SND_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define ORFX_SND_CMD   0x3D3A00
#define ORFX_SND_BANK  0x950000
#define ORFX_SND_AT    0x150000         /* ... in the second PSRAM */
enum { ORFX_SND_VOICES = 4, ORFX_SND_STOP = 7 };
typedef struct {
    uint32_t at[ORFX_SND_VOICES], left[ORFX_SND_VOICES];
    uint8_t  vol[ORFX_SND_VOICES], next, n_cmd;
} orfx_snd_t;
typedef uint16_t (*orfx_snd_rd)(void* user, uint32_t at);       /* a word of the second PSRAM */
void     orfx_snd_reset(orfx_snd_t* s);
void     orfx_snd_cmd(orfx_snd_t* s, unsigned c, orfx_snd_rd rd, void* user);
void     orfx_snd_tick(orfx_snd_t* s, orfx_snd_rd rd, void* user, int16_t* l, int16_t* r);   /* one frame */
uint16_t orfx_snd_status(const orfx_snd_t* s);
#ifdef __cplusplus
}
#endif
#endif
