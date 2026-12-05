/* m92host.h - Gun Force II / R-Type Leo's Irem M92 board for ares's EverDrive PRO model "m92" (Gunforce2 32X MD+FX,
   tools/m92host; R-Type Leo MD-FX uses the same library). Built from FBNeo's M92 driver (FBNeo's licence: non-commercial,
   src/license.txt in the library's folder) with the cart's sound board in place of the real one. Its only input is the
   cart file the kit carries (the program, the core's PSRAM image: the CPU's ROM with the kit's patches, the tiles and
   the sprites) - no ROM set. Loaded by ares at run time (ARES_M92HOST=<the .so / .dll>), never linked into it. */
#pragma once
#include <stdint.h>
#ifdef _WIN32
#define M92H_API __declspec(dllexport)
#else
#define M92H_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* the cart file (as the .32X), its length, the board byte (MiSTer's .mra: 0 R-Type Leo, 6 Gun Force II). 0 = ready */
M92H_API int m92h_init(const uint8_t *cart, uint32_t len, int board);
M92H_API void m92h_reset(void);                       /* the board's reset (the window's + 0x40184) */
M92H_API void m92h_inputs(uint16_t p1, uint16_t p2, uint32_t dip);   /* the window's pad words (12 bits), MiSTer's dip_sw */
M92H_API void m92h_frame(void);                       /* one frame of the board (its vblank at the end) */
M92H_API const uint16_t *m92h_picture(void);          /* the last frame: 320 x 240 BGR555 (the 32X's CRAM order) */
M92H_API int m92h_sndcmd(void);                       /* the next command the CPU sent its sound board, or -1 */
M92H_API uint8_t m92h_peek(uint32_t a);               /* the CPU's RAM 0xE0000-0xEFFFF (a: the full address) */
M92H_API void m92h_poke(uint32_t a, uint8_t v);
M92H_API uint32_t m92h_version(void);                 /* this library's version */
#ifdef __cplusplus
}
#endif
