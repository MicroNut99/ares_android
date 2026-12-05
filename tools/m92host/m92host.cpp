/* m92host.cpp - see m92host.h. Ours (Gunforce2 32X MD+FX); the FBNeo parts it builds on keep their licence. What FBNeo's
   burn.cpp would give the driver is here as the least the M92 driver needs (no driver list, no IPS, no cheats). */
#include "burnint.h"
#include "m92host.h"
#include <vector>
#include <stdlib.h>

/* ---- what burn.cpp gives a driver */
extern struct BurnDriver BurnDrvGunforc2, BurnDrvRtypeleo;
static struct BurnDriver *drv = NULL;
INT32 (__cdecl *BurnExtLoadRom)(UINT8 *Dest, INT32 *pnWrote, INT32 i) = NULL;
UINT32 (__cdecl *BurnHighCol)(INT32 r, INT32 g, INT32 b, INT32 i) = NULL;
INT32 (__cdecl *BurnAcb)(struct BurnArea *pba) = NULL;
UINT8 *pBurnDraw = NULL; INT32 nBurnPitch = 0, nBurnBpp = 2; UINT8 nBurnLayer = 0xff, nSpriteEnable = 0xff;
INT32 nBurnFPS = 6000, nBurnCPUSpeedAdjust = 0x100, nBurnSoundRate = 0, nBurnSoundLen = 0, nInterpolation = 1;
INT16 *pBurnSoundOut = NULL; UINT32 *pBurnDrvPalette = NULL; UINT32 nCurrentFrame = 0;
RomDataInfo *pRDI = NULL; BurnRomInfo *pDataRomDesc = NULL;
bool bDoIpsPatch = false; UINT32 nIpsDrvDefine = 0, nIpsMemExpLen[SND2_ROM + 1] = {};
void IpsApplyPatches(UINT8 *, char *, UINT32, bool) {}
UINT8 Debug_BurnTransferInitted, Debug_GenericTilesInitted, DebugCPU_VezInitted, DebugSnd_IremGA20Initted,
      DebugSnd_MSM6295Initted, DebugSnd_YM2151Initted;
void CpuCheatRegister(INT32, cpu_core_config *) {}
void HiscoreReset(INT32) {}
INT32 is_netgame_or_recording() { return 0; }
INT32 (__cdecl *bprintf)(INT32 nStatus, TCHAR *szFormat, ...) = NULL;
static INT32 __cdecl quiet(INT32, TCHAR *, ...) { return 0; }
INT32 BurnByteswap(UINT8 *p, INT32 n) { for (INT32 i = 0; i + 1 < n; i += 2) { UINT8 t = p[i]; p[i] = p[i + 1]; p[i + 1] = t; } return 0; }
INT32 BurnDrvGetRomInfo(struct BurnRomInfo *pri, UINT32 i) { return drv->GetRomInfo(pri, i); }
INT32 BurnDrvGetRomName(char **psz, UINT32 i, INT32 nAka) { return drv->GetRomName(psz, i, nAka); }
INT32 BurnDrvGetVisibleSize(INT32 *w, INT32 *h) { *w = drv->nWidth; *h = drv->nHeight; return 0; }
INT32 BurnDrvGetAspect(INT32 *x, INT32 *y) { *x = drv->nXAspect; *y = drv->nYAspect; return 0; }
INT32 BurnDrvGetFlags() { return drv->Flags; }
INT32 BurnDrvGetPaletteEntries() { return drv->nPaletteEntries; }
static UINT32 __cdecl hicol(INT32 r, INT32 g, INT32 b, INT32) { return (UINT32)((r >> 3) | (g >> 3) << 5 | (b >> 3) << 10); }

/* ---- the ROMs, from the cart file: tools/m92_cart.sh's pack() undone gives MiSTer's SDRAM image (fpga/sim/mra2sdr.py),
   whose regions hold the ROM files interleaved (checked against both games' ROM sets, docs/27): the CPU's at 0 (byte 2k
   the low file's k, 2k + 1 the high's), the second pair at 0x80000; the tiles at 0xC00000 (32-bit words, byte p = plane
   ROM p); the sprites at 0x400000 the same, reordered in 128-byte units (mra2sdr's reorder). The sound CPU's ROM and the
   GA20's samples are not on the cart (there is no sound board): zeros. */
static std::vector<UINT8> sdr;
static UINT32 unre(UINT32 off) { return (off & ~0x7fu) | (((off >> 2) & 15) << 3) | (((off >> 6) & 1) << 2) | (off & 3); }
static INT32 __cdecl load_rom(UINT8 *d, INT32 *pnWrote, INT32 i)
{
	struct BurnRomInfo ri = {}; drv->GetRomInfo(&ri, i);
	const UINT32 n = ri.nLen, t = ri.nType & 7;
	for (UINT32 k = 0; k < n; k++) {
		UINT8 v = 0;
		if (t == 1) { const UINT32 base = i < 2 ? 0 : 0x80000; v = sdr[base + 2 * k + ((i & 1) ? 0 : 1)]; }   /* h0 l0 h1 l1 */
		else if (t == 3) v = sdr[0xC00000 + 4 * k + (i - 6)];
		else if (t == 4) v = sdr[0x400000 + unre(4 * k + (i - 10))];
		d[k] = v;
	}
	if (pnWrote) *pnWrote = (INT32)n;
	return 0;
}
static bool sdr_from_cart(const uint8_t *f, uint32_t len)
{
	sdr.assign(0x1000000, 0);
	static const UINT32 lo[3] = { 0x000000, 0x400000, 0xC00000 }, hi[3] = { 0x100000, 0x800000, 0xE00000 };
	for (int r = 0; r < 3; r++)
		for (UINT32 a = lo[r]; a < hi[r]; a += 2) {
			const UINT32 c = (a >> 1) & 1, q = a & ~3u;
			UINT32 o = (q >> 2) << 1;
			if (((q >> 22) & 3) == 3) o -= 0x380000; else if ((q >> 22) & 1) o -= 0x180000;
			const UINT32 x = (c ? 0x800000 : 0x100000) + o;
			if (x + 1 >= len) return false;
			sdr[a + 1] = f[x]; sdr[a] = f[x + 1];
		}
	return true;
}

/* ---- the board */
extern void m92h_drv_reset(); extern void m92h_drv_inputs(UINT16, UINT16, UINT32); extern UINT8 *m92h_drv_ram();
extern void (*m92h_cmd_cb)(INT32);
static std::vector<UINT16> pic(320 * 240), draw(320 * 240);
static std::vector<int> cmds; static size_t cmd_r = 0;
static void on_cmd(INT32 d) { cmds.push_back(d & 0xff); }
static bool ready = false;

int m92h_init(const uint8_t *cart, uint32_t len, int board)
{
	if (ready) { drv->Exit(); ready = false; }
	bprintf = quiet; BurnHighCol = hicol; BurnExtLoadRom = load_rom;
	if (const char *e = getenv("M92H_CPU")) { INT32 p = atoi(e); if (p >= 25 && p <= 400) nBurnCPUSpeedAdjust = p * 0x100 / 100; }   /* the V33's clock, % of 9 MHz */
	drv = board == 6 ? &BurnDrvGunforc2 : &BurnDrvRtypeleo;
	if (!sdr_from_cart(cart, len)) return 1;
	nBurnBpp = 2; nBurnPitch = 320 * 2; pBurnDraw = (UINT8 *)draw.data();
	if (drv->Init()) return 2;
	std::vector<UINT8>().swap(sdr);
	m92h_cmd_cb = on_cmd;
	ready = true;
	m92h_reset();
	return 0;
}
void m92h_reset(void) { if (!ready) return; m92h_drv_reset(); cmds.clear(); cmd_r = 0; }
void m92h_inputs(uint16_t p1, uint16_t p2, uint32_t dip) { m92h_drv_inputs(p1, p2, dip); }
void m92h_frame(void)
{
	if (!ready) return;
	if (cmd_r == cmds.size()) { cmds.clear(); cmd_r = 0; }
	drv->Frame();
	nCurrentFrame++;
	pic = draw;
}
const uint16_t *m92h_picture(void) { return pic.data(); }
int m92h_sndcmd(void) { return cmd_r < cmds.size() ? cmds[cmd_r++] : -1; }
uint8_t m92h_peek(uint32_t a) { return ready ? m92h_drv_ram()[a & 0xffff] : 0; }
void m92h_poke(uint32_t a, uint8_t v) { if (ready) m92h_drv_ram()[a & 0xffff] = v; }
uint32_t m92h_version(void) { return 1; }
char *BurnDrvGetTextA(UINT32) { return (char *)""; }
INT32 BurnSynchroniseStream(INT32) { return 0; }
