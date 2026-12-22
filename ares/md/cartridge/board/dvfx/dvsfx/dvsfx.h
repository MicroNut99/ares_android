/* dvsfx.h - DevilutionCD32X FX's sound-effects core for the Mega EverDrive PRO's FPGA: its interface and its C model.
 * After DOOM CD32X's doomsfx (MicroNut99/D32XR_CD32X, fpga/doomsfx, kit 3: console-proven 22 Dec 2026), cut down for
 * Diablo (the owner, 21 Dec 2026: the effects by the FPGA, the music stays the Sega CD's; no reverb): eight voices of
 * IMA ADPCM at 14,700 Hz from the second PSRAM, left / right volume, 16-bit stereo at 44,100 Hz.
 * This model is the definition: the RTL (fpga/sfx/rtl/dvsfx_core.sv) and ares' model give the same samples, word for
 * word. MIT licence. */
#ifndef DVSFX_H
#define DVSFX_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* ---- the cart (EverDrive addresses; an SH2 reads cart A at 0x22000000 + A) ------------------------------------
 * Commands are READS (the SH2s cannot write the cart): a read at DVSFX_CMD + 2b sends the byte b (0-255). Status
 * words at DVSFX_STATUS + 2k. Both lie between the renderer's picture (0x3C0000-0x3D17FF) and its status word
 * (0x3DFFF0); the renderer's command port (0x3E0000-0x3FFFFF) is untouched. */
#define DVSFX_CMD     0x3DC000
#define DVSFX_STATUS  0x3DC200
#define DVSFX_KIT     0x0001
enum { DVSFXS_MAGIC = 0, DVSFXS_KIT, DVSFXS_ACTIVE, DVSFXS_CMDS, DVSFXS_BAD, DVSFXS_TICKS, DVSFXS_LASTOP, DVSFXS_COUNT,
    DVSFXS_N };
#define DVSFX_MAGIC   0x4456      /* 'DV' */

/* ---- the command bytes: a byte with bit 7 set starts a command, its data bytes are 0-127 -----------------------
 * A data byte with no command open, or a command byte before the last one had all its data, is counted as bad
 * (DVSFXS_BAD) and the open command dropped. A voice number of 8-15 is bad too. */
#define DVSFX_OP_PLAY   0x80  /* | voice (0-7): id_hi, id_lo, vol_l, vol_r (4 bytes): id = id_hi << 7 | id_lo */
#define DVSFX_OP_UPDATE 0x90  /* | voice: vol_l, vol_r (2 bytes) */
#define DVSFX_OP_STOP   0xA0  /* | voice */
#define DVSFX_OP_ALLOFF 0xC0  /* every voice stopped */
#define DVSFX_VOICES    8
/* vol: 0-127, out = sample x vol >> 7 into that side */

/* ---- the bank (DVSFX in DVPACKS.BIN, tools: port/tools/make_dvsfx.py), copied to the second PSRAM (cart 0x800000)
 * by the MCU at the start. 16-bit words, big-endian: word 0 'SD' (0x5344), word 1 the sounds' count n; then n
 * entries of 4 words: the sound's first word (32 bits, from the bank's start), its length in samples (32 bits; 0:
 * none); then the sounds: IMA ADPCM, mono, 14,700 Hz - word w holds samples 4w .. 4w + 3, the first in its top nibble;
 * each sound's decoder starts at predictor 0, index 0.
 * Output: a sample every third output sample (14,700 x 3 = 44,100): the core counts its output samples 0, 1, 2 (one
 * count for all voices); at 0 each playing voice decodes its next sample (prev = the last one), or ends when it has
 * none left; its output is prev + ((cur - prev) x W >> 16), W = 21845, 43691, 65536 at counts 0, 1, 2. A voice
 * started (PLAY) reads its entry at the next output sample and plays from it: until its first decode, prev = cur = 0. */
#define DVSFX_BANK_CART  0x800000
#define DVSFX_BANK_MAGIC 0x5344
#define DVSFX_RATE       14700

typedef struct {
    uint8_t  on, look;
    uint16_t id;
    uint8_t  vl, vr;
    uint32_t start, len, pos;    /* pos: samples decoded */
    int32_t  pred, prev;
    int16_t  idx;
} dvsfx_voice_t;

typedef struct {
    dvsfx_voice_t v[DVSFX_VOICES];
    uint8_t  op, need, got, args[4];
    uint8_t  ph;                 /* the output sample's count, 0-2 */
    uint16_t st[DVSFXS_N];
    uint16_t count;              /* the bank's sound count, read with every lookup */
} dvsfx_t;

void     dvsfx_reset(dvsfx_t *s);
void     dvsfx_byte(dvsfx_t *s, uint8_t b);                    /* a command read */
uint16_t dvsfx_status(const dvsfx_t *s, int k);
/* one output sample (44,100 Hz); bank: the bank's words as the PSRAM holds them (host order), nwords long */
void     dvsfx_tick(dvsfx_t *s, const uint16_t *bank, uint32_t nwords, int16_t *l, int16_t *r);

#ifdef __cplusplus
}
#endif
#endif
