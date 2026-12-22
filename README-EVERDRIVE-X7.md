# The Mega EverDrive X7 with a 32X: what the console does (22 Dec 2026)

ares models the Mega EverDrive **PRO** (`--ramcart-type everdrive`) and, since v1.18 (22 Dec 2026), the X7 as far as
this page measured it (`--ramcart-type x7`, desktop: Settings → Options → *Mega EverDrive X7*; its SD card by SPI from the
public notes, unproven - README-CD32X.md, "The SD card"). These are console results on an
X7, measured with the X7 mapper probe (SDCard-DeepStorage, `xseries/x7probe/`: runs 7A07 and 7A08, the owner's videos),
so a game built for the X7 knows what ares does not show. One X7, one SD card.

The ROM: `SEGA SSF` at 0x100 (the extended SSF mapper), `J6CM`, 4 MB (0x000000-0x3FFFFF), `RA` 0x200001-0x207FFF
(32 KB of save RAM on odd bytes), started from the X7's menu with the 32X attached, no disc.

| What | On the X7 |
|---|---|
| The ROM starts as a 32X game with the `SEGA SSF` header | yes |
| The I/O block, read with RV = 1 | `0xA130E4` = `400D` (read twice), `0xA130E6` = `0001`; CTRL0 / CTRL1 / CTRL7 (`F0` / `F2` / `FE`) read back `0000` |
| The same with RV = 0 | `3439 3639 3B39 3A39 3C39 13FC` - not the cart's registers: the 68000 reaches them only with RV = 1 |
| 4 MB of ROM, CTRL0 = `0xC000` (P + X), each window its own bank | right for the 68000 and both SH2s |
| CTRL1 = 7 | window 1 shows bank 7, right for all three CPUs |
| Writing the ROM's PSRAM with W off (`0xC000`) | nothing written (protected) |
| With W on (`0xE000`), inside one 68000 command, both SH2s waiting in SDRAM | written; read right by the 68000 and both SH2s with W off again |
| CTRL0 without X (`0x8000`) | the SH2s still read the cart right; X set again, right |
| Bank 31's upper 256 KB, odd bytes (CTRL1 = 31, window 1 + 0x40000), with W on | written and read back right; **kept through a reset; lost at a power-off**, at offset 0 and 0x3FFA (inside the declared 32 KB) and 0xF800 (outside): after the power came back they read as uninitialised memory (`59 77 F1 17`, `FC 11 9B B2`, `46 C3 4B B1`), neither `FF` nor the saved bytes |

So on the X7 that area is not a save: it held across a reset only because the memory stayed powered. A 32X game on
the X7 saves elsewhere: the Sega CD's backup RAM where there is a Sega CD; the X7's standard save RAM has not been
probed. ares (the PRO model) kept the area and ran every test green; with W left on between the 68000's commands it
stopped the master SH2 at its next read of its own code, so the probe (and DOOM 32X+CD X) turns W on only inside one command.

The owner: the X7 takes more than 4 MB of ROM (at least 7 MB); not probed here.
