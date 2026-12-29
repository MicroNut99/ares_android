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
#define DVSFX_KIT     0x0003     /* 3: the music stream (DVFX 22); 2: the interpolation filter (DVFX 12c); 1: straight lines */
enum { DVSFXS_MAGIC = 0, DVSFXS_KIT, DVSFXS_ACTIVE, DVSFXS_CMDS, DVSFXS_BAD, DVSFXS_TICKS, DVSFXS_LASTOP, DVSFXS_COUNT,
    DVSFXS_MPLACE,               /* kit 3: the stream's bytes taken since its MUSIC command (mod 65,536) */
    DVSFXS_MHELD,                /* kit 3: the samples held because the ring was empty, this track (stops at 65,535) */
    DVSFXS_MWRITTEN,             /* kit 3: the bytes the MCU wrote into the ring since the MUSIC command (mod 65,536) */
    DVSFXS_N };
/* DVSFXS_ACTIVE: bits 0-7 the voices, bit 8 (kit 3) the music playing or waiting for its header */
#define DVSFX_MAGIC   0x4456      /* 'DV' */

/* ---- the command bytes: a byte with bit 7 set starts a command, its data bytes are 0-127 -----------------------
 * A data byte with no command open, or a command byte before the last one had all its data, is counted as bad
 * (DVSFXS_BAD) and the open command dropped. A voice number of 8-15 is bad too. */
#define DVSFX_OP_PLAY   0x80  /* | voice (0-7): id_hi, id_lo, vol_l, vol_r (4 bytes): id = id_hi << 7 | id_lo */
#define DVSFX_OP_UPDATE 0x90  /* | voice: vol_l, vol_r (2 bytes) */
#define DVSFX_OP_STOP   0xA0  /* | voice */
#define DVSFX_OP_ALLOFF 0xC0  /* every voice stopped */
#define DVSFX_OP_MUSIC  0xD0  /* (kit 3) vol, flags (bit 0: loop): the stream from its start - see "the music" */
#define DVSFX_OP_MUSOFF 0xE0  /* (kit 3) the music off */
#define DVSFX_OP_MUSVOL 0xF0  /* (kit 3) vol */
#define DVSFX_VOICES    8
/* vol: 0-127, out = sample x vol >> 7 into that side */

/* ---- the music (kit 3, DVFX 22; after DOOM CD32X's doomsfx kit 6, console-proven 25 Dec 2026): a stream ---------
 * DOOM's stream goes through the cart's SRAM chip; here that chip is the renderer's, and the MCU's writes to the
 * second PSRAM would cut the voices' reads (the core does not give way). So the ring is the FPGA's own block RAM,
 * DVSFX_RING bytes: the MCU writes it at its address DVSFX_RING_MCU + a (krikzz's "mapper io" space, which reaches no
 * memory chip; the mapper takes the bytes as krikzz's MD+ takes its PCM) - the game has the MCU copy the track there
 * a piece at a time (CMD_F_FRD_MEM), ring address after ring address, round and round.
 * MUSIC: the read place and both counts to 0; the core then waits for bytes. A byte is taken only while
 * WRITTEN - PLACE is not 0 (it never plays what was not written since the command; the game keeps WRITTEN - PLACE
 * under DVSFX_RING). First the header, 8 bytes, one a sample: 'M', 'U', 0, flags (bit 0: stereo - it must be set;
 * bit 1: 44,100 Hz - a frame every output sample; clear: 22,050 Hz, a frame every second sample and the sample
 * between halfway from the last), the frame count (32 bits, high byte first; 0: none). Then a byte a frame: IMA
 * ADPCM, the left sample's nibble high, the right's low; both decoders from predictor 0, index 0. With no byte to take
 * the last output is held (DVSFXS_MHELD). After the last frame: loop - the next 8 bytes are a header again (the
 * game sends the track round: header + frames must be a whole number of its pieces); no loop - the music ends.
 * Its output x vol >> 7 goes into both sides' sums before the voices. */
#define DVSFX_RING      16384
#define DVSFX_RING_MCU  0x1830000
#define DVSFX_MUS_MAGIC 0x4D55

/* ---- the bank (DVSFX in DVPACKS.BIN, tools: port/tools/make_dvsfx.py), copied to the second PSRAM (cart 0x800000)
 * by the MCU at the start. 16-bit words, big-endian: word 0 'SD' (0x5344), word 1 the sounds' count n; then n
 * entries of 4 words: the sound's first word (32 bits, from the bank's start), its length in samples (32 bits; 0:
 * none); then the sounds: IMA ADPCM, mono, 14,700 Hz - word w holds samples 4w .. 4w + 3, the first in its top nibble;
 * each sound's decoder starts at predictor 0, index 0.
 * Output: a sample every third output sample (14,700 x 3 = 44,100): the core counts its output samples 0, 1, 2 (one
 * count for all voices); at 0 each playing voice decodes its next sample into its history h[0..7] (h[0] the newest),
 * and after its last sample takes 8 zeros (the filter's tail) before it ends; its output at count p is
 * (sum over k = 0..7 of DVSFX_TAP[3k + p] x h[k]) >> 14 - a 24-tap low-pass at 6 kHz (kaiser 6, gain 3), the
 * interpolation from 14,700 to 44,100 Hz (DVFX 12c: kit 1's straight lines left images of the sound above 7.35 kHz
 * 13 dB under it; this 46 dB with the bank cut at 6 kHz). A voice started (PLAY) reads its entry at the next output
 * sample, its history zero. */
#define DVSFX_TAPS { -8, 30, 158, 267, 72, -620, -1468, -1460, 514, 4635, 9546, 12908, \
                     12908, 9546, 4635, 514, -1460, -1468, -620, 72, 267, 158, 30, -8 }
#define DVSFX_BANK_CART  0x800000
#define DVSFX_BANK_MAGIC 0x5344
#define DVSFX_RATE       14700

typedef struct {
    uint8_t  on, look;
    uint16_t id;
    uint8_t  vl, vr;
    uint32_t start, len, pos;    /* pos: samples decoded (and zeros after the last) */
    int32_t  pred;
    int16_t  idx;
    int32_t  h[8];               /* the history, h[0] the newest */
} dvsfx_voice_t;

typedef struct {
    dvsfx_voice_t v[DVSFX_VOICES];
    uint8_t  op, need, got, args[4];
    uint8_t  ph;                 /* the output sample's count, 0-2 */
    uint16_t st[DVSFXS_N];
    uint16_t count;              /* the bank's sound count, read with every lookup */
    /* the music (kit 3) */
    uint8_t  m_on, m_sact, m_loop, m_vol, m_hc, m_hi, m_phase, m_ok;
    uint16_t m_rp;               /* the ring's next byte */
    uint32_t m_len, m_pos;
    int32_t  m_pred, m_predr, m_prev, m_prevr, m_out, m_outr;
    int16_t  m_idx, m_idxr;
    uint8_t  ring[DVSFX_RING];
} dvsfx_t;

void     dvsfx_reset(dvsfx_t *s);
void     dvsfx_byte(dvsfx_t *s, uint8_t b);                    /* a command read */
void     dvsfx_ring_write(dvsfx_t *s, uint32_t a, uint8_t b);  /* (kit 3) the MCU writes ring byte a (0 .. DVSFX_RING - 1) */
uint16_t dvsfx_status(const dvsfx_t *s, int k);
/* one output sample (44,100 Hz); bank: the bank's words as the PSRAM holds them (host order), nwords long */
void     dvsfx_tick(dvsfx_t *s, const uint16_t *bank, uint32_t nwords, int16_t *l, int16_t *r);

#ifdef __cplusplus
}
#endif
#endif
