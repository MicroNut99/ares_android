/* dvsfx.c - the model (dvsfx.h). Integer arithmetic only, as the RTL does it: >> is arithmetic. From DOOM CD32X's
 * doomsfx.c (MIT), cut down: no reverb, no muffling, no music; the voices IMA ADPCM. */
#include <string.h>
#include "dvsfx.h"

static int32_t clamp16(int32_t x) { return x > 32767 ? 32767 : x < -32768 ? -32768 : x; }

void dvsfx_reset(dvsfx_t *s)
{
    memset(s, 0, sizeof *s);
    s->st[DVSFXS_MAGIC] = DVSFX_MAGIC;
    s->st[DVSFXS_KIT] = DVSFX_KIT;
}

static int nargs(uint8_t op)
{
    switch (op & 0xF0) {
    case DVSFX_OP_PLAY: return 4;
    case DVSFX_OP_UPDATE: return 2;
    case DVSFX_OP_STOP: return 0;
    case DVSFX_OP_ALLOFF: return 0;
    }
    return -1;
}

static void run(dvsfx_t *s)
{
    uint8_t op = s->op, vi = op & 0x0F;
    const uint8_t *a = s->args;
    s->st[DVSFXS_CMDS]++;
    s->st[DVSFXS_LASTOP] = op;
    switch (op & 0xF0) {
    case DVSFX_OP_PLAY:
        if (vi >= DVSFX_VOICES) { s->st[DVSFXS_BAD]++; break; }
        s->v[vi].on = 0; s->v[vi].look = 1; s->v[vi].id = (uint16_t)(a[0] << 7 | a[1]);
        s->v[vi].vl = a[2]; s->v[vi].vr = a[3];
        break;
    case DVSFX_OP_UPDATE:
        if (vi >= DVSFX_VOICES) { s->st[DVSFXS_BAD]++; break; }
        s->v[vi].vl = a[0]; s->v[vi].vr = a[1];
        break;
    case DVSFX_OP_STOP:
        if (vi >= DVSFX_VOICES) { s->st[DVSFXS_BAD]++; break; }
        s->v[vi].on = 0; s->v[vi].look = 0;
        break;
    case DVSFX_OP_ALLOFF:
        for (int i = 0; i < DVSFX_VOICES; i++) { s->v[i].on = 0; s->v[i].look = 0; }
        break;
    }
}

void dvsfx_byte(dvsfx_t *s, uint8_t b)
{
    if (b & 0x80) {
        int n = nargs(b);
        if (s->need) { s->st[DVSFXS_BAD]++; s->need = 0; }
        if (n < 0) { s->st[DVSFXS_BAD]++; return; }
        s->op = b; s->got = 0;
        if (n == 0) run(s); else s->need = (uint8_t)n;
        return;
    }
    if (!s->need) { s->st[DVSFXS_BAD]++; return; }
    s->args[s->got++] = b;
    if (s->got == s->need) { s->need = 0; run(s); }
}

uint16_t dvsfx_status(const dvsfx_t *s, int k)
{
    if (k == DVSFXS_ACTIVE) {
        uint16_t m = 0;
        for (int i = 0; i < DVSFX_VOICES; i++) if (s->v[i].on || s->v[i].look) m |= (uint16_t)(1 << i);
        return m;
    }
    if (k == DVSFXS_COUNT) return s->count;
    return k < DVSFXS_N ? s->st[k] : 0xA55A;
}

static uint16_t rd(const uint16_t *bank, uint32_t nwords, uint32_t w) { return w < nwords ? bank[w] : 0; }

static const int16_t ima_step[89] = {7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60,
    66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
    724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
    4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
    27086, 29794, 32767};
static const int8_t ima_idx[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
static const int32_t TAP[24] = DVSFX_TAPS;

void dvsfx_tick(dvsfx_t *s, const uint16_t *bank, uint32_t nwords, int16_t *l, int16_t *r)
{
    int32_t accl = 0, accr = 0;
    s->st[DVSFXS_TICKS]++;
    for (int i = 0; i < DVSFX_VOICES; i++) {
        dvsfx_voice_t *v = &s->v[i];
        if (v->look) {                                     /* the bank's entry, read at this tick */
            v->look = 0;
            uint16_t magic = rd(bank, nwords, 0);
            s->count = rd(bank, nwords, 1);
            v->on = 0;
            if (magic == DVSFX_BANK_MAGIC && v->id < s->count) {
                uint32_t e = 2 + 4u * v->id;
                v->start = (uint32_t)rd(bank, nwords, e) << 16 | rd(bank, nwords, e + 1);
                v->len = (uint32_t)rd(bank, nwords, e + 2) << 16 | rd(bank, nwords, e + 3);
                v->on = v->len > 0;
            }
            v->pos = 0; v->pred = 0; v->idx = 0;
            for (int k = 0; k < 8; k++) v->h[k] = 0;
        }
        if (!v->on) continue;
        if (s->ph == 0) {
            if (v->pos >= v->len + 8) { v->on = 0; continue; }
            int32_t nx = 0;              /* (past the end: zeros, the filter's tail) */
            if (v->pos < v->len) {
            uint16_t wd = rd(bank, nwords, v->start + (v->pos >> 2));
            int nib = (wd >> (12 - 4 * (v->pos & 3))) & 15;
            int32_t st = ima_step[v->idx], d = st >> 3;
            if (nib & 4) d += st;
            if (nib & 2) d += st >> 1;
            if (nib & 1) d += st >> 2;
            v->pred = nib & 8 ? v->pred - d : v->pred + d;
            if (v->pred > 32767) v->pred = 32767;
            if (v->pred < -32768) v->pred = -32768;
            v->idx = (int16_t)(v->idx + ima_idx[nib & 7]);
            if (v->idx < 0) v->idx = 0;
            if (v->idx > 88) v->idx = 88;
            nx = v->pred;
            }
            for (int k = 7; k > 0; k--) v->h[k] = v->h[k - 1];
            v->h[0] = nx;
            v->pos++;
        }
        int32_t acc = 0;
        for (int k = 0; k < 8; k++) acc += TAP[3 * k + s->ph] * v->h[k];
        int32_t x = acc >> 14;
        accl += (x * v->vl) >> 7;
        accr += (x * v->vr) >> 7;
    }
    s->ph = s->ph == 2 ? 0 : (uint8_t)(s->ph + 1);
    *l = (int16_t)clamp16(accl);
    *r = (int16_t)clamp16(accr);
}
