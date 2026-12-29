/* orfx_snd.c - kit 15's sound, the definition (orfx_snd.h). MIT licence. */
#include <string.h>
#include "orfx_snd.h"

void orfx_snd_reset(orfx_snd_t* s) { memset(s, 0, sizeof *s); }

void orfx_snd_cmd(orfx_snd_t* s, unsigned c, orfx_snd_rd rd, void* user)
{
    const unsigned fx = c & 7;
    s->n_cmd++;
    if (fx == 0) return;
    if (fx == ORFX_SND_STOP) { for (int v = 0; v < ORFX_SND_VOICES; v++) s->left[v] = 0; return; }
    const uint32_t t = ORFX_SND_AT + 8 * fx;
    const int v = s->next;
    s->next = (uint8_t)((v + 1) % ORFX_SND_VOICES);
    s->at[v]   = ((uint32_t)(rd(user, t) & 0x7F) << 16 | rd(user, t + 2)) & ~3u;
    s->left[v] = (uint32_t)(rd(user, t + 4) & 3) << 16 | rd(user, t + 6);
    s->vol[v]  = (uint8_t)(c >> 3 & 31);
}

void orfx_snd_tick(orfx_snd_t* s, orfx_snd_rd rd, void* user, int16_t* l, int16_t* r)
{
    int32_t a[2] = { 0, 0 };
    for (int v = 0; v < ORFX_SND_VOICES; v++)
    {
        if (!s->left[v]) continue;
        a[0] += (int16_t)rd(user, s->at[v]) * s->vol[v];
        a[1] += (int16_t)rd(user, s->at[v] + 2) * s->vol[v];
        s->at[v] = (s->at[v] + 4) & 0x7FFFFF;
        s->left[v]--;
    }
    for (int i = 0; i < 2; i++) { a[i] >>= 4; if (a[i] > 32767) a[i] = 32767; if (a[i] < -32768) a[i] = -32768; }
    *l = (int16_t)a[0]; *r = (int16_t)a[1];
}

uint16_t orfx_snd_status(const orfx_snd_t* s)
{
    unsigned on = 0;
    for (int v = 0; v < ORFX_SND_VOICES; v++) if (s->left[v]) on |= 1u << v;
    return (uint16_t)(0xB000 | on << 8 | s->n_cmd);
}
