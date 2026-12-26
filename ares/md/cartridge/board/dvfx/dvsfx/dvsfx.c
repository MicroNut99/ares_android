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
    case DVSFX_OP_MUSIC: return 2;
    case DVSFX_OP_MUSOFF: return 0;
    case DVSFX_OP_MUSVOL: return 1;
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
    case DVSFX_OP_MUSIC:                                   /* (kit 3; the low nibble is not looked at) */
        s->m_vol = a[0]; s->m_loop = a[1] & 1;
        s->m_on = 0; s->m_sact = 1; s->m_hc = 0; s->m_rp = 0; s->m_out = 0; s->m_outr = 0;
        s->st[DVSFXS_MPLACE] = 0; s->st[DVSFXS_MHELD] = 0; s->st[DVSFXS_MWRITTEN] = 0;
        break;
    case DVSFX_OP_MUSOFF:
        s->m_on = 0; s->m_sact = 0; s->m_out = 0; s->m_outr = 0;
        break;
    case DVSFX_OP_MUSVOL:
        s->m_vol = a[0];
        break;
    }
}

void dvsfx_ring_write(dvsfx_t *s, uint32_t a, uint8_t b)
{
    if (a >= DVSFX_RING) return;
    s->ring[a] = b;
    s->st[DVSFXS_MWRITTEN]++;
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
        if (s->m_on || s->m_sact) m |= 0x100;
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

static void ima(int nib, int32_t *pred, int16_t *idx)
{
    int32_t st = ima_step[*idx], d = st >> 3;
    if (nib & 4) d += st;
    if (nib & 2) d += st >> 1;
    if (nib & 1) d += st >> 2;
    *pred = nib & 8 ? *pred - d : *pred + d;
    if (*pred > 32767) *pred = 32767;
    if (*pred < -32768) *pred = -32768;
    *idx = (int16_t)(*idx + ima_idx[nib & 7]);
    if (*idx < 0) *idx = 0;
    if (*idx > 88) *idx = 88;
}

/* the music's sample of this tick into m_out / m_outr (dvsfx.h "the music") */
static void music(dvsfx_t *s)
{
    const int avail = s->st[DVSFXS_MWRITTEN] != s->st[DVSFXS_MPLACE];
    if (s->m_sact && !s->m_on) {                           /* the header, a byte a sample; the output as it was */
        if (!avail) return;
        const uint8_t b = s->ring[s->m_rp];
        s->m_rp = (uint16_t)((s->m_rp + 1) % DVSFX_RING); s->st[DVSFXS_MPLACE]++;
        switch (s->m_hc) {
        case 0: s->m_ok = b == 0x4D; break;
        case 1: if (b != 0x55) s->m_ok = 0; break;
        case 2: break;
        case 3: if (!(b & 1)) s->m_ok = 0; s->m_hi = (b >> 1) & 1; break;
        case 4: s->m_len = (uint32_t)b << 24; break;
        case 5: s->m_len |= (uint32_t)b << 16; break;
        case 6: s->m_len |= (uint32_t)b << 8; break;
        default:
            s->m_len |= b;
            if (s->m_ok && s->m_len != 0) s->m_on = 1; else s->m_sact = 0;
            s->m_pos = 0; s->m_pred = 0; s->m_idx = 0; s->m_predr = 0; s->m_idxr = 0; s->m_phase = 0;
            break;
        }
        s->m_hc = (uint8_t)((s->m_hc + 1) & 7);
        return;
    }
    if (!s->m_on) return;
    if (s->m_phase) { s->m_phase = 0; s->m_out = s->m_pred; s->m_outr = s->m_predr; return; }
    if (!avail) {
        if (s->st[DVSFXS_MHELD] != 0xFFFF) s->st[DVSFXS_MHELD]++;
        s->m_out = s->m_pred; s->m_outr = s->m_predr;
        return;
    }
    const uint8_t b = s->ring[s->m_rp];
    s->m_rp = (uint16_t)((s->m_rp + 1) % DVSFX_RING); s->st[DVSFXS_MPLACE]++;
    s->m_prev = s->m_pred; s->m_prevr = s->m_predr;
    ima(b >> 4, &s->m_pred, &s->m_idx);
    ima(b & 15, &s->m_predr, &s->m_idxr);
    s->m_pos++;
    if (s->m_hi) { s->m_out = s->m_pred; s->m_outr = s->m_predr; }
    else { s->m_out = (s->m_prev + s->m_pred) >> 1; s->m_outr = (s->m_prevr + s->m_predr) >> 1; s->m_phase = 1; }
    if (s->m_pos >= s->m_len) {                            /* the last frame: round again (a header next) or the end */
        s->m_on = 0; s->m_hc = 0; s->m_phase = 0;
        if (!s->m_loop) s->m_sact = 0;
    }
}

void dvsfx_tick(dvsfx_t *s, const uint16_t *bank, uint32_t nwords, int16_t *l, int16_t *r)
{
    int32_t accl, accr;
    s->st[DVSFXS_TICKS]++;
    music(s);
    accl = (s->m_out * s->m_vol) >> 7;
    accr = (s->m_outr * s->m_vol) >> 7;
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
