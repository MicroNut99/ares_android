# ares CD32X

> **New in v1.21 (29 Dec 2026):** the **link cable**: [two windows on one computer](#link-cable-two-consoles-in-two-windows)
> or [two computers over the network](#link-cable-over-the-network-two-computers); the cart cores of DOOM32X_SDFX kit 7,
> DevilutionX_32X_SDFX (`dvfx3`-`dvfx5`) and [OutRun CD32X kits 15 and 16](#outrun-cd32xs-core-kits-15-and-16-v121-29-dec-2026);
> the EverDrive PRO's timer counts milliseconds.
>
> **New in v1.18 (22 Dec 2026):** every working branch merged into main; **SD card controllers** - the Mega EverDrive
> PRO's MCU (a folder as the card) and the **Mega EverDrive X7** (Settings → Options → *Mega EverDrive X7*; its SD card
> by SPI: a card image or a folder, from public notes, unproven on a console) - choose the card in Settings → Options →
> *EverDrive SD card*, or `--ramcart-type x7 --sdcard <folder|image>` headless. See
> [The SD card: controllers for deep storage](#the-sd-card-controllers-for-deep-storage-v118-22-dec-2026). The Linux
> build (`ares-cd32x-linux-x64-cd32x-latest.tar.gz`) now comes with every update in `cd32x-latest`.

ares v148 with a **RAM cart** for Sega CD + 32X ("CD32X") games: the cart that the
Kobo / OpenLara / OpenJazz / Hurrican / SuperTux / OutRun / Sonic CD boot stacks copy
the game into. Without it those discs stop at the boot splash in every emulator.

## Use (Windows)

1. Download `ares-cd32x-windows-x64.zip` from this repository's **Releases**
   (`cd32x-latest`), unzip, run `ares.exe`. Keep the files of the zip together (`m92host.dll` beside
   `ares.exe` is what R-Type Leo / Gunforce2 MD+FX need to play: see the EverDrive PRO section).
2. Put your Sega CD BIOS files in the **`bios`** folder next to `ares.exe` as `bios_CD_U.bin`
   (US), `bios_CD_J.bin` (Japan) and `bios_CD_E.bin` (Europe): ares uses them by default.
   (Or set them in **Settings → Firmware → Mega CD**.) The 32X boot ROMs are built in.
3. **Settings → Options → Mega Drive Settings**: `Mega CD 32X: RAM cart` is on by
   default. Pick the **cart type** (the paged **16MB-PCB-CD32X**, a **Mega EverDrive PRO**, or a **Mega EverDrive X7**:
   see below) and which **cart (1-9)** is in the slot; *EverDrive SD card* picks the folder or image that is the cart's
   SD card (see "The SD card" below); **Create** makes that cart as a blank
   16 MB file (it asks before replacing one that exists). *Write-protect* if wanted. The choice
   applies at the next load.
4. **Load → Sega → Mega CD 32X**, pick the game's `.cue`.

ares keeps running when its window loses focus (Settings → Drivers → Input → *When focus is
lost: Block input*): the game and its music go on, and keys typed in other windows don't reach
it. Choose *Pause emulation* there for upstream's behaviour, or *Allow input* to keep a
controller working while another window is in front.

Each cart is saved (battery-backed, like the real cart) to `Systems\RAM Cart 16 MB-<n>.ram`
next to `ares.exe`: nine separate carts, each shared by every disc you run with it, exactly
as a physical cart is. Carts marked *(none)* in Options have no file yet: the first game that
runs with one creates it, or press **Create**. (A `RAM Cart 16 MB.ram` from the
first build becomes cart 1.) Games that know only the 4 MB cart see its layout: after reset
the 16 MB board shows pages 0 and 1, which is the 4 MB cart.

### Link cable: two consoles in two windows

**Settings > Options > Link cable (two ares windows)**, beside the RAM cart settings. It joins controller port 2 of two
ares windows on one computer, as a Genesis "system link" cable joins two consoles. Tick it, open ares twice, load the
game in both. The first window is console 1 and is played with the controls set for *Controller Port 1*; the second is
console 2, played with those of *Controller Port 2*. Both are heard and played at once, focused or not; the status line
says which console a window is and whether the other answers. The second window keeps its own cart file. A window that
is paused counts as a pulled cable until it goes on. Each window can have a sound output of its own (Settings > Audio).

Made for OutRun CD32X V39 (which polls the port). Games that take the port's TH interrupt (D32XR's link code) get it:
DOOM32X_SDFX V22's co-op runs between two consoles (29 Dec 2026).
Not modelled: the port's serial (UART) mode. Headless: `ARES_LINK=<name>:1` and `:2`, one for each process;
`ARES_LINK_NOISE=<n>` spoils one of the lines in about one read of n, to test a driver's checks and resends (each process
says at its end how many reads were spoilt, and how often both consoles drove a data line). DevilutionX_32X_SDFX kit 61's
link test runs on it.

The EverDrive PRO's TIMER register (`0xA130D6`) counts milliseconds, as krikzz's `base_io.sv` does (until 29 Dec 2026
ares stepped it at each read).

### Link cable over the network: two computers

**Settings > Options > Link cable over the network**: *Host*, *Join*, *Stop*. For Mega Drive and 32X cartridges (not games
that need the Sega CD).

1. Both: the same ares and the same game, loaded.
2. One presses **Host**: the line under the buttons shows this computer's addresses.
3. The other types that address and presses **Join**. The game starts anew on both, each player at a console of their own,
   with the controls of *Controller Port 1*.

UDP port 32320 at the host. In one house: the host's local address, and ares let through the firewall. Over the internet:
a private network such as Tailscale on both (its 100.x address), or that port forwarded in the host's router. The two
computers speak to each other alone; the other player sees your address. A game that reads the EverDrive's SD card (DOOM32X_SDFX):
each computer needs the same files in its own card folder; ares does not compare them.

How it works (`desktop-ui/program/netplay.cpp`): the cable's signals do not travel. Each computer runs both consoles, the
other player's in a second ares process that is not seen, and only the buttons travel. So each computer does twice the
work, a button counts a few frames after it was pressed (half the round trip and two frames; the status line shows it),
and both wait when the line stops. Every 64 frames the two computers compare the consoles' memories and say so if they
differ. The host's timing, cart and region settings hold on both; the cart starts blank and nothing is saved; no save
states, rewind, run-ahead, reset or cheats meanwhile. If a player leaves or the line is dead for 10 seconds, the game goes
on alone, as with the cable pulled. Command line: `--link-host`, `--link-join <address>`.

Tested 29 Dec 2026 with OutRun CD32X V40: a linked race between two ares on one Linux computer over a line made bad on
purpose (40-60 ms, 5 % lost), the four consoles' memories equal through all 3,776 frames. Host, Join and Stop from the Options page, a player who
leaves, a dead line (10 seconds) and a different game (refused) tried the same way. Not run yet between two real
computers, nor on Windows. For tests: `ARES_NET_TEST=<delay ms>,<jitter ms>,<loss %>`, `ARES_NET_LOG=1`,
`ARES_NET_PRESS=<frame>:<buttons, hex>,...`.

## Mega EverDrive PRO (16 MB)

The EverDrive PRO's extended SSF mapper with its write bit makes it 16 MB of RAM for a 32X
program: tested on a console with the CD32X BootCamp's `edtest` ROMs (all 27 banks, the 68000 and
both SH2s, 0 bad words). ares has it in three ways:

| How | What ares does |
|---|---|
| **A `SEGA SSF` ROM with no SRAM entry in its header** (Load → Mega 32X or Mega Drive) | The ROM in the EverDrive's 16 MB, as the EverDrive menu starts it. Its save RAM is bank 31 (512 KB, the `.ram` save file). `edtest` shows the console's result: ALL TESTED BANKS OK. (A `SEGA SSF` ROM *with* an SRAM entry keeps the standard board here - on the console the EverDrive's mapper is on for it too, and bank 31 is the memory the OS saves; build such a probe without the entry to run it in ares.) |
| **The RAM cart of a CD32X disc** (cart type *Mega EverDrive PRO*) | The disc boots with the EverDrive as a launcher leaves it: write on, banks 0-7 in windows 0-7, CART_IN released. Carts 1-9 are `Systems\EverDrive PRO 16 MB-<n>.ram`. (A model, not the console: see below.) |
| **The cartridge boot** (Windows: Settings → Options → *EverDrive launcher* → Browse to `EDCD.32X`, cart type *Mega EverDrive PRO*, then Load the disc; headless: `--ramcart-type everdrive --ramcart-boot EDCD.32X`) | What the console does (25 Oct 2026): it boots the launcher from the EverDrive, which starts the Sega CD itself and hands over to the disc's stack; the EverDrive stays the cartridge at `0x000000`. The disc's saves in the EverDrive's bank 31 land in the cart file. CD32X BootCamp `docs/12`. |
| **A 32X+CD cartridge ROM loaded first** (Windows: Load the `.32x`, then the disc; cart type *Mega EverDrive PRO* in Options; headless: `--machine 32x --game <rom> --disc <cue> --ramcart-type everdrive`) | A `SEGA SSF` ROM that needs the Mega CD goes into the EverDrive PRO chosen in Options and boots from it, as the PRO runs a ROM from its SD card (the 32X+CD Plutonia cartridge writes its own memory). Its memory and save are the cart's file in `Systems`. Any other ROM, or another cart type: a normal cartridge, as before. |

| Register (write-only, /TIME) | |
|---|---|
| `0xA130F0` CTRL0 | `P X W L C . . . . . . R R R R R`: taken only with P (bit 15) set. X = 32X mode (no effect), W = write enable, L = LED, C = CART_IN (no effect on the console: the EverDrive stays the cartridge), R = the bank in window 0 |
| `0xA130F2`-`FE` CTRL1-7 | the bank (0-31, bits 0-4) in each 512 KB window of cart `0x080000`-`0x3FFFFF` |

**What the console settled (25 Oct 2026, CD32X BootCamp `edw0`, `edsave`, the cartridge boot), and
ares models since this build:**
- With W = 1, a 68000 write to anything but the cart (work RAM, the VDP, the Sega CD) disturbs the cart
  while an SH2 reads it: the read comes back 0 and the word changes. ares: an SH2 cart read within 1 µs
  of such a write returns 0 and takes the 68000's data (deterministic, not exact). A launcher that leaves
  W on fails in ares as on the console; the one that turns W on only inside its copies boots.
- With the 32X on, the 68000 cannot write cart `0x000100`-`0x07FFFF` directly: ares drops it (a copy goes
  through another window with that bank mapped in).
- The C bit changes nothing on the console. The "RAM cart" use above is kept for discs booted the normal
  way with another cart.
- Bank 31 is the EverDrive's battery RAM, kept on its SD card as `bram.srm` (256 KB) when the ROM's
  header declares save RAM (ares: the `.ram` file). Banks 0-29 are PSRAM and the EverDrive menu wipes
  them at every run; ares does too when it boots a launcher (below), otherwise it keeps the 16 MB in the
  cart file.
- **An SH2 that reads the cart while the 68000 holds RV = 1 gets garbage** (26 Oct 2026, CD32X BootCamp
  `edsave3`: 965,207 bad of 978K reads, answered about four times faster than real ones). A real cartridge
  is held off by the 32X until RV = 0; the EverDrive answers. ares: such a read returns a pseudo-random
  word (the same in every run), so code or data an SH2 fetches from the cart during a 68000 copy crashes
  in ares as it does on the console. `ARES_RV_GARBAGE=0` holds the SH2 instead (a real cart's behaviour),
  `ARES_RV_GARBAGE=1` gives every cart the EverDrive's rule, `ARES_RV_LOG=1` prints which SH2 read where
  (`RV-CART M pc=... pr=... addr=...`). Use `--interpreter` for it: the recompiler keeps code it has
  already translated and only sees the reads it has not.
- **The EverDrive menu wipes banks 0-29 every time it starts a ROM** (edsave). ares: a launcher boot
  (`--ramcart-boot`, or the GUI's EverDrive launcher) fills banks 0-29 with the pattern before it puts the
  launcher in, at power-on and at a reset, so every start loads the whole game again, as on the console.
  Bank 31 (the save RAM) is kept.
- **An SH2 word or long access at an address that is not a multiple of its size stops the console** (a
  CPU address error: OpenJazz's red screen, 27 Oct 2026, from a sun drawn with an odd word read). ares let
  it through. Now the interpreter (`--interpreter`) takes the SH2's address errors as the console does
  (the core had them, compiled out); the recompiler still lets them through. `ARES_SH2_ADDRESS_ERRORS=0`
  turns them off.
- Still a choice in ares: byte writes to the registers, a console reset.

### The cart's FPGA configuration: `mega-pro.rbf` (7 Nov 2026)

**Before building one:** [README-FPGA-FINDINGS.md](README-FPGA-FINDINGS.md) - what ares cannot show about a core
on the console bus, and the rules the cores that work on the console follow (8 Nov 2026).

The EverDrive PRO's FPGA (Cyclone IV E EP4CE15) is what its configuration file makes it. **If a file named
`mega-pro.rbf` sits in the same folder as the ROM the EverDrive menu starts - a CD32X launcher
`EDCD_*.32X` too - the menu loads it instead of the built-in mapper** (krikzz/mega-ed-pub `fpga/README.md`).
Console, 7 Nov 2026: Metal Slug CD32X v46 boots and plays with krikzz's `map_ssf` build beside its launcher.
This is how a port puts its own hardware on the cart (MicroNut99/FBNeo_MetalSlug `fpga/README_FOR_AI.md`).

ares finds it on its own: **at load it looks for `mega-pro.rbf` in the launcher's folder** (headless
`--ramcart-boot`, the Windows/Linux *EverDrive launcher* setting, or the folder of a `SEGA SSF` ROM loaded
first into the EverDrive) and tells which configuration it is by its SHA-256. ares does not run a bitstream:
it models what the configuration is.

| `mega-pro.rbf` | ares |
|---|---|
| none | the built-in SSF mapper, as before |
| krikzz's `map_ssf` (sha256 `00bb72f4...`; also what Quartus 25.1 Lite builds from his sources, byte for byte) | the SSF mapper - the same run, picture for picture (checked: Metal Slug v46, frame 2400 identical with and without it) |
| krikzz's `map_smd`, `map_smd_cd`, `map_svp`, `map_mcd`, `SE` | recognised, not modelled: a warning, and ares runs the SSF mapper (the console would run that file) |
| one of our own, with a `mega-pro.rbf.ares` beside it (one line: the model's name) | that model, when this build has it; otherwise the warning. Models so far: `ssf`, `dracx` (Dracula X CD32X), `gotx` (Gate of Thunder CD32X), `tomba` (Tomba CD32X) |
| the M92 cores of R-Type Leo 32X MD+FX and Gunforce2 32X MD+FX (all 26 in the owner's kits to 5 Dec 2026: R-Type Leo to core 0x0209, Gun Force II to 0x0219) | model `m92`: **the game plays** (v1.17, below) |
| one of our own, with a `mega-pro.rbf.ares` beside it (one line: the model's name) | that model, when this build has it; otherwise the warning. Models so far: `ssf`, `jfgeo` |
| Jumping Flash CD32X's core (sha256 `aeaddfec...`, MicroNut99/JumpingFlash_CD32X `fpga/jfgeo` at 4afaa87) | `jfgeo`: the SSF mapper and the cart geometry engine (below) |
| anything else | the warning; the SSF mapper |

#### R-Type Leo and Gun Force II play (v1.17, 5 Dec 2026)

Put the kit's `.32X` and its `mega-pro.rbf` in one folder (as on the SD card) and load the `.32X` (**Load → Mega 32X**): a
`SEGA SSF` ROM with a `mega-pro.rbf` beside it goes into the Mega EverDrive PRO by itself, whatever cart Settings → Options
has (before v1.17 a plain 32X ROM was always a normal cartridge, and the game said NO M92 CORE IN THE CART). The Windows zip has
**`m92host.dll` beside `ares.exe`** (Linux: `bin/libm92host.so`): the Irem M92 board, built from FBNeo's M92 driver
(`tools/m92host`; FBNeo's licence, non-commercial, in `m92host_FBNeo_license.txt`) with the cart's sound board. It
reads the game from the kit's own cart file - **no ROM set is needed**, and the kit's patches are in what you play.
The pad (player 1 and 2), the options menu (lives, difficulty, cheats, pause, reset), the sound commands (the
effects and the CD music, with the tracks and `.cue` beside it as on the SD card) all reach the game. Without the
library ares can only replay a recording (`M92_REPLAY`) and the game says there is no core. `ARES_M92HOST=<file>`
names another library, `M92_LIVE=0` turns it off, `M92_TRACE=1` prints a line a second. **Every play is recorded** in `m92_last_play.rec` beside ares
(each frame's pad and switches, each poke; ~1 KB a second, no game data; `M92_REC=0` none): the board is deterministic, so
`tools/m92host/m92h_replay` plays the file back frame for frame - send that file with a fault seen in ares. FBNeo's M92 is not the
cart's core: **a green run here is never a console pass.**

The log says what it found: `[EverDrive PRO] mega-pro.rbf: krikzz map_ssf (the extended SSF mapper) (sha256
00bb72f427bcc35b...): modelled as 'ssf'`. `--no-rbf` (headless) or `ARES_RBF=0` ignores the file. A port that
adds an engine to the cart adds its model to `ares/md/cartridge/board/everdrive-pro.cpp` (`rbfModels`) on a
branch, with the console's word on it - a green ares run is never a console pass.

### MD+: the music from the SD card (v1.12 registers, v1.13 sound; 24 Nov 2026)

krikzz's MD+ (`mapper/lib_base/mdp.sv`, in every EverDrive PRO core built with `MDP_ON`, `map_ssf` among them) plays
CD audio tracks from the SD card. ares models it on the EverDrive PRO cart type, as the console does:

| | |
|---|---|
| **On** | A `.cue` with the game's name beside its ROM (`OutRun_MD+_v33.32X` + `OutRun_MD+_v33.cue`), as the EverDrive's OS turns MD+ on for a ROM with one. The `.cue`'s tracks: BINARY (raw CD audio, 44.1 kHz 16-bit stereo) or WAVE, one file for the disc or one a track. `ARES_MDP_CUE=<file>` names another `.cue`; `ARES_MDPLUS=1` turns the registers on without one (nothing to play); `ARES_MDP=0` turns MD+ off. |
| **Registers** (cart addresses; the core compares `addr[21:0]` on the cart's `/CE`) | `0x03F7FA` = `0xCD54` opens them (any other value closes). `0x03F7F6` / `0x03F7F8` read `0x5241` `0x5445` ("RATE") while open. `0x03F7FE`: a command; reads `0xFFFF` while one runs, a second is held behind it. |
| **Commands** | `0x11tt` play track tt once, `0x12tt` play track tt repeated, `0x13xx` stop. |
| **On a 32X** | the 68000's writes to the cart's first 512 KB with RV = 1 reach the registers (the console, OutRun V33, 23 Nov 2026); the cart's memory takes none of them but `0x03F7F6`-`0x03F7FF`. |
| **Log** | `ARES_MDP_LOG=1`: every register access and command. `ARES_W0_LOG=1`: every 68000 write to the cart's first 512 KB with the 32X on. |

Guessed, not measured: how long a command takes (ares: to the next frame) and the volume (full scale). With a Sega
CD booted from its disc the cart answers at `0x400000`, so MD+ would be at `0x43F7FA` - untested on the console and
not modelled. A green ares run is never a console pass.

### The SD card: controllers for deep storage (v1.18, 22 Dec 2026)

A game can keep its data in files on the flash cart's SD card and fetch it while it runs (MicroNut99/SDCard-DeepStorage:
the bar is a 1x CD-ROM, 150 KB/s). Each cart reaches its card its own way, so ares has **SD card controllers**, one a
cart model, in `ares/md/cartridge/board/sdcard/` (more as each cart's probe runs on the console):

| Controller | Cart | From the game | The card in ares | Status |
|---|---|---|---|---|
| `medpro` | Mega EverDrive PRO (`--ramcart-type everdrive`) | krikzz's MCU behind the FIFO at `0xA130D0` (`edio.hpp`): its file system - DIR_LD, FOPN, FRD, FWR, FPTR, FINFO, the bulk copy FRD_MEM into the cart's PSRAM with SYSSTAT's busy bit | a **folder** | proven on the console (16-21 Dec 2026); speeds here mean nothing (the MCU's timer steps a millisecond a read) |
| `x7` | Mega EverDrive X7 (`--ramcart-type x7`) | the card's **SPI port** at `0xA130E0-E7` (`x7.hpp`): the game speaks SPI and FAT itself | a **card image** (a raw file: its sectors from 0), or a **folder** made into a FAT32 volume at load (an MBR, one partition at sector 2048, 4 KB clusters, long names; the folder is never changed - the game's writes stay in memory for the session) | reading proven on the console (22 Dec 2026, run 5D06); writing not yet |
| `none` | - | the SD registers do not answer | - | |

**Choosing the card:** headless `--sdcard <folder|image>`; desktop Settings → Options → *EverDrive SD card* (Folder ... /
Image ...); or `ARES_SD=<path>` (and, for the PRO, `ARES_EDIO_SD=<folder>` as before). The cart model picks the
controller; `ARES_SD_CONTROLLER=medpro|x7|none` tries another on the same cart. `ARES_SD_LOG=1` prints the SPI card's
commands, `ARES_X7_LOG=1` every X7 register access, `ARES_EDIO_LOG=1` the PRO's MCU commands.

**The X7's registers** (krikzz's `extended_ssf-v2.txt`; proven on the owner's X7, 22 Dec 2026: SDCard-DeepStorage
`xseries/x7sd`, run 5D06 - v1.18's map, `0xA130E2` data and other configuration bits, came from public notes and was wrong):
`0xA130E0` data - a write clocks a byte (D0-D7) and a read gives the byte that came back; with bits 1 + 2 of `0xA130E6`
(16-bit auto-read) every read gives a word and fetches the next, the first read a dummy, the sector's CRC taken by the mode.
`0xA130E4` status - `0x400D`. `0xA130E6` configuration - bit 0 = 1 the card not selected, bits 1 + 2 the auto-read mode.
The console reads 202 KB/s in that mode, 103 KB/s a byte at a time; ares models no time. Writing (CMD24) is modelled but
has not run on a console. The card behind it: SDHC version 2 in
SPI mode (CMD0, 8, 9, 10, 12, 13, 16, 17, 18, 24, 25, 55, 58; ACMD41 ready at the second, ACMD13, 23), CRCs not checked.

**The 68000 and the cart with RV = 1:** a read of `0x880000`-`0x9FFFFF` while RV = 1 never ends on the console. ares
answered it; now it says so (`[32X TRAP] ... with RV = 1 (PC ...)`), and `ARES_RV68K_TRAP=1` stops there (exit code 9).

**A Sega CD with an empty tray:** `ARES_NO_DISC=1` with `--disc <any .cue>` (headless) attaches the Sega CD and leaves the
tray empty - how a cartridge game that uses the Sega CD for its sound only is played. A game that has the Sub-CPU read a
file waits for good there (DOOM's X7 build, 22 Dec 2026, found this way). `ARES_SUBCMD_LOG=1` prints each command the
68000 writes to the Sub-CPU (`0xA1200E`), with the first three command words and the PC.

**The X7 cart model** (README-EVERDRIVE-X7.md, console 22 Dec 2026): the PRO's extended SSF mapper; the I/O block
(the SPI and the mapper's registers, which read back `0x0000`) answers the 68000 only with RV = 1 when the 32X is on;
no MCU (nothing at `0xA130D0`), no MD+, no `mega-pro.rbf`; bank 31's upper 256 KB keeps its odd bytes through a reset
but not a power-off (ares fills them with noise when the cart is loaded, as after the X7's power came back).

**Checked in ares against the console (22 Dec 2026):** the probe that passed on the X7 (`X7SD.32X`, run 5D06) runs to
its end on this model (`--machine 32x --ramcart-type x7 --sdcard <image>`) with the console's results: the card started,
FAT32 mounted, the folder and the file found, the test files right in both modes, DOOM_II.WAD's 3,358,293 bytes with the
sum `D5BB8D40`. (v1.18's test ROM spoke the old, wrong registers.) The same folder through the PRO's MCU (`--ramcart-type
everdrive`): STATUS `A5`, FOPN, FRD of 512 bytes, the sum equal. The folder's FAT32 volume passes `fsck.fat` and
`mtools` reads every file back byte for byte.

**MD+ and the PRO's card:** on the console the MCU leaves the card's commands unread while MD+ is on (SDCard-DeepStorage
`medpro` section 4b). ares says so once (`[edio TRAP]`) and answers anyway; `ARES_EDIO_MDP=1` drops the bytes as the
console does.

### The sound core of DOOM32X_SDFX and OpenLara32X_SDFX (v1.20, 25 Dec 2026)

A 32X game on the Mega EverDrive PRO with **no Sega CD**: the cart's FPGA plays the sound. The core (`fpga/doomsfx` in
MicroNut99/D32XR_FX, branch `sdcard`; the built files in MicroNut99/SDCard-DeepStorage `rbf/`) is krikzz's `map_ssf`,
unchanged, with a sound player beside it: 6 effect voices from a bank in the cart's second memory chip, and a music
voice. ares models it as the rbf model `doomsfx` - the C definition the RTL equals sample for sample in Verilator.

- **Kit 6** (v1.20): the music voice plays stereo files and **a track streamed from the SD card**: the game has the MCU
  copy the file 8 KB at a time into the cart's 512 KB SRAM chip (the MCU's `0x1000000`, a ring), the core reads it
  through a queue of 128 words and not while the MCU has the chip, at 22,050 or 44,100 Hz. Status word 8
  (`0x3FFE10`): the ring's place; word 9: the samples held for an empty queue.
- **The `.rbf` is known by its SHA-256**, kit 3 (DOOM32X_SDFX V11-V15), kit 4, kit 5, kit 6 (DOOM32X_SDFX V18 / V19,
  OpenLara32X_SDFX V4) and kit 7 (DOOM32X_SDFX V20 on: 8-bit music, a queue of 256 words): no `.ares` sidecar. One model
  serves them all and says kit 7 to the game.
- **To run a game**: the EverDrive PRO as the cart, the game's folder as the card (`--sdcard <the folder that holds
  DOOM32X_SDFX/>`, or `ARES_EDIO_SD`), the `.32x` with `mega-pro.rbf` beside it as the game. Headless:
  `ARES_32X_TIMING=console ares-headless --machine 32x --game <.32x> --ramcart-type everdrive --ramcart-boot <.32x>
  --sdcard <card folder>`.
- **Against the console** (the owner's PRO, 25 Dec 2026): the time both SH2s stand still for the stream's pieces, a
  second - DOOM32X_SDFX V18 19.0 ms on the console, 18 in ares; OpenLara32X_SDFX V4 15-18 ms, 14-16 in ares. The
  console's core held 29-30 samples at a track's start; ares holds none. The MCU's copies into the SRAM chip keep the
  model from the ring for their own time, taken at the start of the frame's samples.
- What ares did not show: V18's crackling in busy scenes on the console (six voices and the music, each at the core's
  full scale, into the mix's clamp) - the model clamps the same way, but no test here played a busy scene.

### OutRun CD32X's core, kits 15 and 16 (v1.21, 29 Dec 2026)

The renderer core `orfx` also plays OutRun's FM effects (the start signals, the checkpoint chime, the beeps, the coin)
from the cart's second memory chip, so they sound with no Sega CD, over MD+'s music. The model is the definition the RTL
is checked against (`board/orfx/orfx_snd.h`): four voices, 44,100 Hz, 16-bit stereo; an effect is one console read of
`0x3D3A00 + 2c`; status word 19 (`0x3D3026`) has the voices playing and the commands taken.

- Kit 15 (`orfx15`) and kit 16 (`orfx16`) are known by the SHA-256 of their `mega-pro.rbf`. **Kit 15 played the effects
  from wrong addresses on the console**; ares does not model that fault, so kit 15 sounds right here. Use kit 16.
- `ARES_ORFX_SND_LOG=1` prints each effect the game asks for, `ARES_ORFX_KIT=15` or `16` picks the kit.

### Error traps and injected faults (11 Nov 2026)

ares answers every read at once, has no address glitches, loses no word on the bus and has no MCU taking the cart's
memory over USB. The console has all of these. So the models **trap** what the real hardware would get wrong and can
**inject** the console's faults, to exercise a game's handling of them. A green ares run is never a console pass;
a run with no trap and with the faults handled is the least to ask before a console run.

| Trap / fault | Where | What it catches or does | Fatal (`stop`) |
|---|---|---|---|
| `ARES_ORFX_TRAP=log\|stop\|off` | board/orfx/orfx_board.h (OutRun CD32X's renderer, model `orfx`) | the traps below: one line each (the first 20 of a kind), a count at the end; `stop` ends the run at the first fatal one (exit code 77) | |
| WORD_WHILE_BUSY | orfx | a command word or SYNC while the core draws: the real core queues 1024 and applies them after the frame; the model would at once - the game must wait for idle | yes |
| SEQ_GAP | orfx | a word lost (same A17 as the last word, another address): the core ignores the rest of the unit; the game must send it again | no |
| SEQ_DUP | orfx | a word read twice (same A17 and address): dropped | no |
| UNIT_WRONG | orfx | a unit's CHECK wrong (sum or count) or its GO refused: none of its writes are made (they wait for a right CHECK) | no |
| NOT_ON | orfx | a command word before the core's key (after a console reset the core is off) | yes |
| BAD_OP / DATA_OVERRUN | orfx | in step: an unknown command, a SELECT of no memory, DATA with nothing selected or past the memory's end | yes (no with faults injected) |
| SHOW_DRAWING / READ_DRAWING | orfx | the buffer being drawn shown, or its picture or colours read | yes |
| SLOW / STUCK | orfx | a frame over 33 ms / 500 ms of the core's time | no / yes |
| RUNAWAY | orfx | a sprite line reading over 1024 words (garbage sprite data: seconds of drawing) | yes |
| SLOTS | orfx | more than 253 colours in a frame | no |
| ROM1_READ | everdrive-pro.cpp, orfx | the console read banks 16-30 while the core is on (the core's PSRAM: on the console the answer is the core's bus) | yes |
| `ARES_ORFX_FAULT=dup=N,gap=N,pair=N,slow=K,hang=F,pic=N,st=N` | orfx | inject: a word in N read twice / lost / two in a row lost (A17 then looks right: only the CHECK's count catches it); the core K times slower; the core hangs after F frames; `pic`: 1 read in N of the picture, its colours or its line table arrives as another word (the console's blinking pixels, OutRun run 11: the V9 disc counts them - `E<n>/<m>` - and reads the picture again); `st`: a status word with a bit wrong (the game reads those until two reads agree). The words given wrong are counted at the end | |
| `ARES_ORFX_FAULT=tile=N,gfx=1` | orfx | inject into the memories only the core reads (no check on the bus sees them): `tile`: every N frames one bit of the core's tile RAM turns over; `gfx`: one bit of its copy of the graphics is wrong from the start. OutRun's V11 disc asks the core (kit 13: `SUM`, status bit 6, words 16-18) for the sum of a page of tile RAM every 8th picture and of the graphics before the first one, compares with its own and sends a wrong page again: its lower status row ends in `K`, or in `!` with `GFX <the core's>/<the game's> TILE <pages> P<last>` above every other second. The sums asked are counted at the end | |
| `ARES_ORFX_KIT=12` (`11`, `10`) | orfx | the core as an older kit had it: 12 no SUM (status bit 6 clear; a SUM word is a BAD_OP trap), 11 nor the picture's sum (bit 5), 10 nor run-length pictures (bit 3). What a disc meets when an old mega-pro.rbf is still on the SD card: OutRun's console run of 13 Nov was a V12 disc on a kit 10 core, and `=10` gives its screen to the character (`PL35840`, no `K`); the V13 disc says `OLD FPGA CORE ON SD` | |
| `ARES_EDP_USB=period=P,len=L,at=A,chip=C` | everdrive-pro.cpp (any model) | inject a USB read of the cart's memory (edlink memrd): every P ms, L bytes from MCU address A on PSRAM chip C (0: banks 0-15, 1: banks 16-31), ~1 byte a us; a console read of that chip meanwhile gets the word at the MCU's address, as krikzz's mem_ctrl does. `[edp usb]` lines, a count at the end | |
| `ARES_32X_TRAP=1` | md/m32x (`m32xTrap`) | an SH2 access to the VDP registers, frame buffer or palette while FM = 0, a 68000 one while FM = 1 (the console makes the SH2 wait there; ares let it through) | |
| chip 1 is the engine's | everdrive-pro.cpp (dracx, gotx) | a console read of banks 16-30 once DraculaX's engine is on | |
| `DRACX_FEEDLOG=<file>` | everdrive-pro.cpp | every sector DraculaX's core asks for and gets, in order | |
| `ARES_RV_GARBAGE=1`, `ARES_RV_LOG=1` | everdrive-pro.cpp | an SH2 read of the cart while RV = 1: the EverDrive's answer (garbage) for every cart / which SH2 read where | |

**What ares cannot trap at all: the pins.** ares' memories are ideal: a write lands where the model says. On the
console a core that shares the EverDrive's SRAM with the console must never let the SRAM's address change while its
WE is on (OutRun CD32X kit 9: stray tiles in tile RAM and specks in the picture, never seen here). That trap lives
in the core's Verilator bench (CannonballCD32X `fpga/orfx/sim/tb_orfx.cpp`, "TRAP SRAM"); a core is not ready for
the console until its bench has the memories' own rules as traps and counts none. The whole report:
[README-FPGA-FINDINGS.md](README-FPGA-FINDINGS.md) section 7.
**And the bus between two readers.** ares gives every read the right word. On the console both SH2s read the cart
over one bus, and a core whose answer follows the address pins loses it the moment the address moves on to the
other SH2's read - OutRun CD32X run 11: single words of the picture wrong for a frame, in fixed places. The trap
is the bench's again ("TRAP HOLD": the address moves on 40-100 ns before the data is taken; the answer must not
change), the cure a registered answer held 80 ns, and the game's own check of what it read (section 7, item 7).
`ARES_ORFX_FAULT=pic=N` gives wrong words on purpose to exercise that check.

**The trap ares cannot have, and what replaces it:** the USB side taking the cart's memory during a run. It froze
DraculaX CD32X v14-v25 (MicroNut99/DraculaX_32X docs/177-178): the MCU's address and OE replace the console's on the
chip, nothing waits, nothing is told. `ARES_EDP_USB` shows what a game does when it happens; on the console, OutRun's
renderer core counts the MCU's accesses of the cart's memory while it is on (`fpga/orfx`, debug registers 80-95, word
15 bits 11-0; `or_poll.py` prints "MCU MEMORY ACCESSES" when any). The rule for every kit: **during a run the USB side
reads only the status page (0x1830000), never 0x0000000-0x17FFFFF.**

**PC Engine CD cores: `dracx` and `gotx` (12 Nov 2026).** Dracula X CD32X (MicroNut99/DraculaX_32X) and Gate of
Thunder CD32X (MicroNut99/Gate-of-Thunder_CD32X) run a whole PC Engine CD on the cart. Both boot and play on the
console. ares models each with the port's own C machine (`ares/md/cartridge/board/dracx/`, `gotx/`), chosen by a
`mega-pro.rbf.ares` naming it. Their **error traps** print `[dracx TRAP]` / `[gotx TRAP]` when a run does what the
console's cart would not serve, and `ARES_32X_TRAP=1` prints the 32X accesses the console makes an SH2 wait for.
The list, what ares still cannot show, and the checks for a new PC Engine CD core are in
[README-FPGA-FINDINGS.md](README-FPGA-FINDINGS.md) section 6. `scripts/cd32x-pce-trap-test.py` makes a launcher that
fires the chip 1 traps (no game data).

**The CD32X cart compositor, `cartfx` (in main since v1.11, 16 Nov 2026; before that on the branch `fpga-cartfx`).** One engine for Hurrican,
Jazz Jackrabbit REV and SuperTux REV (CD32X-BootCamp `cartfx/`: the specification and reference model in
`model/`, the engine beside krikzz's unchanged `map_ssf`, three builds). ares knows the `.rbf` files by their
SHA-256 (`cartfx/quartus/RBF_SHA256.txt`; models `cartfx-hur`, `cartfx-oj`, `cartfx-stx`) and answers with the
reference model (`ares/md/cartridge/board/cartfx/`): krikzz's mapper until the key, then SH2 reads of cart
0x3E0000-0x3FFFFF are the engine's. Its time: after a GO the engine is busy for the model's estimate of the engine's
own time (within 0-20 % of the Verilog alone) x `CARTFX_SPEED` percent (110 by default since 29 Nov 2026; 120 before; an
UPLOAD 125 ns a word: "Hurrican CD32X's cart core on the console against ares" below; for the SH2's reads of the
window use `ARES_32X_TIMING=everdrive`), and the words sent
meanwhile wait in the cart's queue, so a SHOW takes effect when the cart's would. Traps `[cartfx TRAP]`: words lost
to a full queue; the 68000 writing the cart while the engine composes. `CARTFX_TRACE=1` prints each GO. A `SEGA SSF` 32X ROM goes into the EverDrive without a disc too (`--machine 32x --ramcart-type everdrive`),
with the `mega-pro.rbf` from its folder - so the engine's console test runs as on the console:
`ares-headless --game CFXTEST.32X --machine 32x --ramcart-type everdrive --ramcart ed.ram --frames 3600` (BootCamp
`cartfx/test`). The scheduler keeps the time it takes off the threads, in nanoseconds (`Scheduler::reducedNs()`),
for the model's clock: a u64 of `Thread::Second` units holds only two seconds. Hurrican's v3 and v4 cores
(15 Nov 2026; v4 is the one that passes CFXTEST on the console) are known as `cartfx-hur` too: the model answers
their diagnostic counters 10-14 with 0.

**DevilutionCD32X FX's renderer, `dvfx`, and the SD card's bulk copy (21 Dec 2026; on the branch `dvfx`).** The
renderer beside krikzz's `map_ssf` (MicroNut99/DevilutionCD32X `fpga/rtl/`, its `FX_04.md`), chosen by a
`mega-pro.rbf.ares` naming `dvfx` (the fit's `.rbf` changes with every build). Until the key (command-port reads of
0x4456, 0x4658, 0x0F01) the cart is `map_ssf`; then the SH2s' reads of cart 0x3C0000-0x3FFFFF are the renderer's: the
finished picture at 0x3C0000 (320 x 224, two pixels a word), the status at 0x3DFFF0, the command port at 0x3E0000 + 2w.
The words are drawn by the game's own model (`ares/md/cartridge/board/dvfx/fxm`, copied unchanged: `SOURCE.md5`), on a
byte copy of the PSRAM kept up to date with the cart's writes. A picture keeps the renderer busy `DVFX_FRAME_US`
(15,000 by default - FX_03.md's RTL median, an estimate) from its FRAME; the words meanwhile wait in a 1,024-word
queue. Traps `[dvfx TRAP]`: a word lost to a full queue, a word that is no command, a PSRAM read at bank 28 or above,
a read of the PSRAM the SD card's copy is filling. `DVFX_TRACE=1` prints each picture.
The EverDrive's MCU (`edio.hpp`) now does `CMD_F_FRD_MEM` 0xCB, the bulk copy from the card (BootCamp docs/15): the
file's bytes into the PSRAM at the FCI address, busy for the console's ~5,000 KB/s + 1 ms a command (`ARES_EDIO_KBS`),
SYSSTAT's strobe (bit 3, toggling at each read) and busy bit (bit 1) as krikzz's `ed_halt_app` waits for them; an
SH2 cart read while the copy runs reads 0xD0D0, as the console's do, with `[edio TRAP]`. The MCU's TIMER counts
milliseconds from v1.21 (before, a step per read). Run: the ROM with `mega-pro.rbf` and
`mega-pro.rbf.ares` beside it, `--machine 32x --ramcart-type everdrive`, `ARES_EDIO_SD=<the card's folder>`.
DevilutionCD32X's `tests/dvtest` (DVTEST 1) runs to DONE here: 2,539 frames played, 169 pictures read back, all equal
to the PC model's; four SD copies while the renderer draws, both right. A green run here is never a console pass.

**DevilutionX_32X_SDFX (the project's name since 28 Dec 2026; the repository is still MicroNut99/DevilutionCD32X), as of
its kit 56 (29 Dec 2026).** The `.rbf` has not changed since kit 42: `mega-pro.rbf` step 13, model `dvfx5` - the
renderer, the sound core (`dvsfx`: effects, speech, the music's stream), the lights' core (`dvlt`) and the store
(`dvst`, 256 KB the SH2s write a byte a read). `dvfx/fx.h` is kit 56's (the renderer's model `fxm` is unchanged).
- *The cart as kit 56 uses it.* The first PSRAM's low 4 MB is what the 32X sees: the ROM, the level's pack at
  0x206000 (1,744 KB), the hero's look's stubs at 0x3BA000, the speech table at 0x3BF000, the renderer's picture at
  0x3C0000, the store's window at 0x3D4000, the sound core's commands at 0x3DC000, the store's at 0x3DC400, the
  lights' core at 0x3DC800. Above it only the renderer reads (by whole address; the SH2s cannot): the loading
  pictures at 0x400000, the hero's look at 0x500000, a level's far monsters at 0x580000 (new in kit 56, up to 1 MB).
  The second PSRAM (0x800000, 6 MB) is the sound bank. All of it arrives by the MCU's bulk copy from the SD card.
- *The lights' core's time (29 Dec 2026).* The model made a window at once and never said busy; the game's count of
  status reads a window (its timing row's `LT 1/n`) was 0 here and 205 (town) / 878-1,185 (dungeon) on the owner's
  console (kit 41's video, 28 Dec). Status word 2 bit 15 is now set for 264 clocks of 50 MHz after `B0` and 16.2
  clocks a cell of the model's work for each light, one after another - fitted to the core's Verilator run
  (`fpga/lt/sim`, 400 single lights: clocks = 16.21 x cells - 256; a light of radius 10 is ~9,550 clocks, 0.19 ms).
  The row now reads `LT1/153` to `LT1/1113` in the dungeon here. `DVLT_BUSY=0`: as before.
- *The console's speed against `ARES_32X_TIMING=everdrive`*, from the game's timing row (ms a game tick: T all, L
  the game's logic, D the drawing's commands, W waiting for the renderer). **Kit 56 on the owner's console (his videos
  of 29 Dec 2026) against kit 56 here:** town, console `T50 L1-2 D15-17 W30-34` - here `T50 L2 D16-17 W31`; a dungeon
  level in play, console (Diablo's level 12) `T50 L7-10 D20-30 W9-22`, lights' core `LT1/152-210` - here (Diablo's
  levels 4 and 5, Hellfire's 1) `L8-11 D20-31 W10-22`, `LT1/153-190`; with panels open the console drops to F17
  (`T57`). The town agrees to the millisecond; the dungeon is the same range on other levels. (Kit 41's video had
  `L9` in the town and `L20-22` in the dungeon: that was kit 41, not the console - kit 56 does not show it.)
  Costs tried here before those videos came (the cart's read x2 and x3, a cached line from the cart x3, frame buffer
  reads x3 and writes x12, SDRAM reads x2.5, an SDRAM line x3): none is needed. **The `everdrive` figures are
  unchanged.**
- *A level's load*, the game's own count on the timing row (`LD`, tenths of a second, the fades not in it; then the
  SD card's copies: `P` the level's pack, `S` sounds, `F` far monsters, `K` the hero's look). Console, kit 56: the
  town `LD20 P1 S2 F0 K0` (Hellfire and Diablo), Diablo's level 12 `LD43 P2 S0 F0 K0`. Here: the town `LD19-20 P1
  S2`, Diablo's level 1 2.9 s, level 4 5.3 s, level 5 7.8 s, Hellfire's level 17 13.0 s (its generator 10.1 s),
  level 20 6.7 s, the card's copies 0.1-0.3 s of each. The town's load agrees; a dungeon's load is the SH2 making
  the level on both. Older videos, panel off to panel on, the fades in it: Diablo town -> level 1 5.4 s, Hellfire
  town -> level 17 10.2 s, town -> level 24 9.9 s.
- *Not modelled:* the renderer's time a picture beyond `DVFX_FRAME_US`; the sound
  core's and the store's own busy times.
A green run here is never a console pass.

**Tomba CD32X's engine, `tomba` (21 Nov 2026; on the branch `tomba-engine`).** A PS1 drawing machine beside krikzz's
`map_ssf` (MicroNut99/Tomba_CD32X `fpga/tomba_core.sv`): a GTE, the game's model drawing loops, DrawOTag's walk, the
PS1 GPU's decoder and a rasteriser into two 8-bit 320 x 224 pictures the SH2 copies out. Build 10 is known by its
SHA-256 (`934271eb27c3381a...`, model `tomba`). The model (`ares/md/cartridge/board/tomba/`) is Tomba's own C
(`tools/m1`: tgte.c, tmodel.c, tgpu.c), checked bit for bit against the Verilog in Tomba's `tools/m1/rtl/tb_core.cpp
SHADOW=1` (frames, model draws, uploads, every latch / counter / window read). After the key (reads of 0x3F0000 + 2 x
0x4346, 0x5442, 0x0C01 in that order) SH2 reads of 0x3E0000-0x3FFFFF are the engine's; queued words wait 1,024 deep
(FULL from 768) while the engine is busy for its estimate (50 MHz clocks, within 1-3 % of the Verilog alone) x
`TOMBA_SPEED` percent (100 by default). Traps `[tomba TRAP]`: words lost to a full queue, a walk past 1,000,000 nodes.
`TOMBA_TRACE=1` prints each command. Tomba's console test runs as on the console: `ares-headless --game TBTEST14D.32X
--machine 32x --ramcart-type everdrive --ramcart ed.ram --frames 1500` with build 10's `mega-pro.rbf` beside it
(PICTURE RIGHT, WRONG 0, the slave SH2 reading throughout - as on the console, 21 Nov 2026).

**U-R-R's engine (in main since v1.7; engine version 3 since v1.8; version 5 since 12 Nov 2026; version 6 since 16 Nov 2026; version 7 since 31 Dec 2026).** U-R-R (MicroNut99/rev32xcd, `cartridge/`) is a plain 32X cartridge
**Jumping Flash's geometry engine (branch `jfgeo-rbf`).** JumpingFlash_CD32X's 14 MB EverDrive PRO with
FPGA build (`JFFPGA=1`): its `mega-pro.rbf` is krikzz's `map_ssf` plus a geometry engine that reads the stage
in the PSRAM and writes finished triangle lists into its SRAM, read by the SH2s through window 3 (cart
`0x180000-0x1FFFFF`). ares runs the game's reference model (`ares/md/cartridge/board/jfgeo/jfgeo.c`, copied
from `fpga/jfgeo/`; the Verilog matches it byte for byte in Verilator) with the engine time taken from the
Verilog's clock counts. On when the `.rbf` beside the launcher is that core (its SHA-256, or a
`mega-pro.rbf.ares` saying `jfgeo`); `ARES_JFGEO=1` / `0` forces it on / off. 7 Nov 2026, console timing,
World 1-1: 30 fps with the core, 20 fps with the same launcher and no core.

**U-R-R's engine (branch `urr-fpga`).** U-R-R (MicroNut99/rev32xcd, `cartridge/`) is a plain 32X cartridge
ROM, not a launcher: its `mega-pro.rbf` is krikzz's `map_smd` plus U-R-R's engine, which answers reads of
the cart's last 32 KB (`0x3F8000-0x3FFFFF`) and draws the game's effects for the Genesis VDP (shockwave
rings, glow + ripple, spinning lettering; engine v4: each letter its own motion; engine v5: the solar storms -
512 particles off the burning stars, storm fronts, flares, a hit counter for the player; engine v6: 16 coloured
lights - muzzle flash, shots, explosions - summed into plane B; engine v7: the starfield). ares models it with the game's own C++ reference model
(`ares/md/cartridge/board/urr-fx/urr_fx.h`, copied from `cartridge/fpga/model/`; the Verilog matches it bit
for bit in simulation). It is **on whenever U-R-R's ROM is loaded** (its header title starts `U-R-R`) - as on
the console with the `.rbf` beside the ROM; `URR_FPGA=0` turns it off (the game then runs as on any other
cart), `URR_FPGA=1` forces it on for any 32X ROM.
**Console-proven 8 Nov 2026** (U-R-R v111 with its engine v3.1 `mega-pro.rbf`). Version pairs: U-R-R v109 needs
engine v2 (ares v1.7), U-R-R v110 on needs engine v3 (ares v1.8), v120 engine v4, v123 on engine v5 (main since
12 Nov 2026: the storms, console-proven with U-R-R v124), v139 on engine v7 (31 Dec 2026: the engine's own starfield, `stars.inc`; checked with U-R-R v142 and THE WARP in `ares-headless`, console timing); with a lower engine version the game falls back to its
own 32X effects for what that engine lacks (no storms, the letters still). The model has no address lines: what the console fix of v3.1 changed (the
engine decodes A21-A15 only, because the 68000's reads through the 32X's 0x900000 bank window carry A23) is
in the Verilog only, and the model's answers are the same.
## A custom FPGA core on the EverDrive PRO: Rayman CD32X's compositor (`fpga-rayman`, in main since 21 Dec 2026)

The Mega EverDrive PRO loads a `mega-pro.rbf` that sits next to the ROM into its FPGA instead of its own mapper. Rayman
CD32X (MicroNut99/Rayman_32X_RAM, `fpga/`) puts a compositor there, beside krikzz's SSF mapper (unchanged): the master
SH2 sends each sprite as a command (the address of a cart read is the data, since the SH2s cannot write the cart), the
FPGA fills the frame's 16 x 8 cells from the background picture and draws the sprites over them in the EverDrive's
SRAM, and the SH2s copy the finished cells into the 32X frame buffer. The interface, to the bit, is
`ares/md/cartridge/board/rayfx/rayfx.h`.

**On real hardware: it works (the owner's console, 8 Nov 2026).** Rayman R4 (the 14 MB EDCD build, `FX=1`) with
`mega-pro.rbf` next to `Rayman_EDCD_R4_EDCD_14MB.32X` played on the console.

| What | Result |
|---|---|
| The console (NTSC Sega CD + 32X, Mega EverDrive PRO), 8 Nov 2026 | **works** (the owner's test of R4 with the rbf) |
| `mega-pro.rbf` (Quartus Prime 25.1std Lite, EP4CE15F23C8) | md5 `02278f98e16b9df294718cb1849ea1f1`; 6,828 logic elements (44 %), 130,048 memory bits (25 %), 12 9-bit multipliers |
| Timing (50 MHz) | met at every corner: setup slack 3.618 ns (slow 85C), 4.656 ns (slow 0C), 13.013 ns (fast 0C); hold 0.453 / 0.402 / 0.158 ns |
| The same project with only krikzz's map_ssf (the baseline) | byte for byte his published rbf (md5 `3ea59e17f1c34f322da2ffb68f0aa3ec`) |
| Verilog against the C model (Verilator, Rayman's `fpga/sim`) | 0 words differ (random backgrounds and sprites, console reads cutting in) |
| ares, this branch, `ARES_RAYFX=1` | six world tours of Rayman R4: no stop screen; Pink Plant Woods 1 walking at 60 fps, the master's sprite drawing 0 ms |
| ares, `ARES_RAYFX` unset (no rbf) | the game finds no compositor and draws as before |

Not measured on the console yet: its frame rate with and without the rbf, and how long the FPGA takes per frame while
the SH2s use the cart (the engine waits whenever the console reads or writes the PSRAM). Those numbers are the next
calibration of this model, which is instant (the hardware is not).

**In ares:** `ARES_RAYFX=1` in front of the command gives the EverDrive PRO board the compositor (as if the rbf were
next to the launcher); without it the board is the standard EverDrive. The model is the same C the game's port was
written against (`rayfx.c`) and its state goes into save states. In main since 21 Dec 2026 (the owner's word). A green run in ares is never a console pass; this one has its console pass above.

## Use (Android)

1. Install `ares-cd32x-android-arm64.apk` from the **`android-latest`** release
   (Android 8 or newer, 64-bit ARM). Allow installs from your browser or file manager.
2. Open it and allow **"manage all files"**: a `.cue` names its `.bin` by path, so ares reads
   your game folders directly. Its own files go in `/sdcard/ares/`.
3. **Settings → Sega CD BIOS**: pick your BIOS files. **RAM cart**: which 16 MB cart (1-9) is in
   the slot. During play, *Insert RAM cart…* in the menu swaps carts (the game restarts, as on
   the console); each game remembers the cart it last ran with.
4. Browse to a `.cue` and tap it. Discs boot as **Sega CD 32X + RAM cart**; long-press a game to
   boot it as plain Sega CD instead, or to add a Sega CD disc to a 32X / Genesis cartridge.

The carts are `/sdcard/ares/Systems/RAM Cart 16 MB-<n>.ram`, the same format and names as on
Windows: copy it between the PC's `Systems\` folder and the phone to carry a loaded cart over.
Save states go in `/sdcard/ares/States/`.

Controls: the on-screen 6-button pad, or a controller (X = A, A = B, B = C, L1 = X, Y = Y,
R1 = Z, Start, Select = Mode; R2 holds fast-forward). Back or ☰ opens the menu (save / load
state, reset, log, quit). *Show fps and COMM12 STATE* in Settings shows the boot stack's status.

## What is emulated

| | |
|---|---|
| 68000, Mega CD mode | cart at `0x400000`-`0x7FFFFF`; with the 32X on, only while RV = 1 |
| 68000, 32X windows | `0x880000` (cart 0-512 KB), `0x900000` + bank `0xA15104` |
| SH2 | `0x02000000` (cached) / `0x22000000` (cache-through), read only; stalls while RV = 1 |
| CART_IN | not asserted: the console boots the disc and the SH2 boot ROMs take the `_CD_` path |
| 8 / 16 MB paging | window 0 = cart `0x000000`-`0x1FFFFF`, window 1 = `0x200000`-`0x3FFFFF`; page register `0xA130F0` (window 0) / `0xA130F2` (window 1), even-byte write, page on D8-D10; reset: window 0 = page 0, window 1 = page 1. The 8 MB board decodes D8-D9 (pages 4-7 mirror 0-3); the 4 MB cart ignores the writes |
| Save states | include the cart's SRAM and page registers |

Open hardware questions (whether `/TIME` reaches the board with ADEN = 1, RV timing)
are **not** settled by this emulation: the page register is accepted whether or not
RV is set. Treat a pass here as "the code is right", not "the board will work".

Sega CD + 32X **cartridge** games with CD audio (Sonic 32X Plus, OpenTyrian + Sega CD)
load with **Load → Sega → Mega 32X**; when the cart's header lists the CD, ares asks for
the `.cue` too.

## Console timing: the 32X hardware matching mode

**What it is:** ares running CD32X games at the console's speed, so a game can be profiled and tuned
in ares instead of burning a disc for every test. **Off by default** (ares as released keeps
upstream's timing, which runs 32X games faster than the console).

**Turning it on:**
- **Windows:** the menu **Settings > Real Sega 32X Hardware Timing** (a tick). It takes effect at once,
  also in a running game, and is remembered.
- **ares-headless:** `ARES_32X_TIMING=console` in front of the command (`--stats` prints the frame rate
  and the accesses per picture once a second).

**Status, 29 Oct 2026 (v1.5):**
- One model in `main`: the costs of cart, frame buffer and SDRAM accesses, the VDP's 4-word write
  FIFO and fill, the two SH2s waiting for each other on the shared bus, cache line fills, the SH-2's
  division unit (39 clocks), access counters (`ares-headless --stats`, `--profile`), and the SH2's own
  instruction timings (branches, BT/BF taken, multiplies, TAS, load-use and MAC stalls) in the
  interpreter and the recompiler.
- "console" uses the costs the timing probe measured on the owner's console (NTSC Sega CD + 32X,
  28 Oct 2026), and a shared-bus model fitted to the games' own console readings (Hurrican's B1
  benchmark, checked with OpenLara): see "Calibration against the games" below.
  `ares/md/m32x/bus-internal.cpp` lists every number.
- v1.3/v1.4's "console" ran the games about 30 % slower than the console; v1.5 is within the
  console's own ranges for Hurrican B1 and for OpenLara in the same place (Caves, the rebuilt
  profiler disc filmed on the console on 29 Oct).

**"everdrive" (29 Nov 2026): the console with the Mega EverDrive PRO's FPGA core as the cart.** `ARES_32X_TIMING=everdrive`.
Fitted to the SH2 copy times of Super Turrican 2 32X MD+FX on the owner's console, read from every frame of its videos
(the program's timing line): a whole 8-bit picture from the cart, 28,672 words, **19.3 ms on the console with the slave SH2
idle off the shared bus, 19.5 here** ("console": 17.2); **~22.5 ms with the slave reading uncached SDRAM in a tight loop,
22.5 here** ("console": 22.6 then 24.9 once the cart was fitted); the game's start (logos, title) second by second within
~10 %. What changed from "console": the cart's reads (9.2 / 10 / cfill 2.2 for 7.6 / 8.3 / 1.8 - the EverDrive core's cart
is ~20 % slower than the probe's), the other SH2's SDRAM read's hold on the bus (6 for 9.7), the probe's own shared-bus
turns (cont=2 for the Hurrican fit). Use it for anything on the EverDrive PRO with an FPGA core.

### Why the probe: the 32X's bus arbitration is not fully documented

Sega's 32X hardware manual gives ranges, not the arbitration itself: how the two SH2s, the 68000 and
the VDP share the bus and the frame buffer, and what one costs the other. Those timings come from
**our own measurements on the console, which are not published anywhere else.**

Tuning ares to games' frame rates alone did not work. Jazz's open sky and its caves make the same
memory accesses per picture in ares (counted), yet run at 10 and 18-20 fps on the console. A frame
rate mixes too many costs. The probe measures each cost by itself instead.

### The data used

**Console readings of the games** (the owner's console, NTSC Sega CD + 32X, RAM cart or EverDrive):

| Game, build | Place | Console | ares as released |
|---|---|---|---|
| Jazz Jackrabbit, R5 16 MB, profiler build | Diamondus 1, start (sky, sun) | **10 fps or less** (video, 19 Oct 2026) | 29 fps |
| Jazz, R5 | Diamondus 1, purple cave | **18-20 fps** (video, 19 Oct) | 23 fps |
| Jazz, R5 | Diamondus 1, open, foreground grass | **10 fps** (video, 19 Oct) | 19 fps |
| Jazz, R5 | Diamondus 2, level-end tally (camera still) | **10 fps** (video, 19 Oct) | - |
| Jazz, REV EverDrive | Diamondus 1, in front of the giant waterfalls | **3-5 fps** (video, 27 Oct) | - |
| Hurrican, P1 | stage 1, timing line on | **19.9 fps**: AI 6, MAP 0, CPY 3, SPR 2, OVR 1, HUD 1, WAIT 30 ms (photo) | 29.9-30 fps: HUD 12-15, WAIT 6-10 |
| OpenLara, v1.4 | Caves | **frame 64-110 ms**, drawing 43-103 ms | frame 41 ms |
| Jumping Flash, V24 EverDrive + its `mega-pro.rbf` (the cart geometry engine) | World 1-1, the start | **about 11 fps** with 1,600-1,700 triangles (video, 8 Nov 2026) | 30 fps (v1.7, branch `jfgeo-rbf`, an earlier build) |
| Jumping Flash, V23 EverDrive + rbf | World 2-2 | **8-14 fps** with 400-450 triangles (video, 8 Nov) | 20-30 fps (an earlier build) |
| Jumping Flash, V23 EverDrive + rbf | World 1-1's bonus stage | **30 fps** (80-100 triangles) | 30 fps |
| Road Rash CD32X, v207 timing disc (EverDrive PRO + its `mega-pro.rbf`, the rrfx renderer) | the first three races, self-playing (`DEMO=1`) | **to be filmed** (the SH2's frame part by part, below) | 19-29 fps ("console", branch `roadrash-rrfx`) |

The Jazz counter could not show less than 10 then, so "10" means "10 or less".

**The manuals:**
- Sega 32X hardware manual: cart reads 6-15 wait states on a 2-clock bus cycle; frame buffer reads
  5-12 waits, writes 1-3 through the VDP's 4-word FIFO (3 clocks a word, 5 when full).
- Hitachi SH7604 (SH-2) manual: the instruction timings.

**ares's own counts** for the same scenes (`cd32x-bus-jh`, `--stats`): per picture, Jazz makes
about 26,000-31,000 cart reads, 12,000-14,000 frame buffer writes and 53,000-56,000 SDRAM writes.
With the Genesis plane on, the idle slave SH2 also made about 460,000 SDRAM reads per picture.
Jazz R7 and Hurrican P2b no longer do that.

**The timing probe** (CD32X BootCamp, `probe/`): one screen of numbers measured by the master
SH2's own free-running timer. It covers:
- each instruction kind;
- cart, SDRAM, frame buffer and overwrite reads and writes;
- cache hits and line fills;
- 32X registers;
- the frame buffer in the blank and in the picture;
- the VDP fill;
- the frame and line length;
- a Sega CD command's round trip;
- the shared bus: each SH2 access while the other SH2 hammers each memory.

| Probe line (clocks an access) | ares as released | Console, RAM cart (28 Oct 2026) | Console, EverDrive |
|---|---|---|---|
| MUL.L back to back / BRA+NOP | 1.0 / 2.0 | 3.8 / 3.0 | not measured |
| CART RD.W / RD.L / LINE | 7.0 / 13.0 / 60.1 | 9.1 / 17.4 / 66.4 | |
| SDRM RD.W (uncached) / WR.W / WR.L / LINE / cache hit | 1.0 / 1.0 / - / 13.1 / - | 11.2 / 1.5 / 2.0 / 11.3 / 1.5 | |
| FB RD.W / WR.W alone / back to back | 6.0 / 5.0 / - | 8.2 / 1.5 / 4.8 (the VDP's FIFO) | |
| FILL256 (clocks) | 384 / 400 | 800 | |
| COMM read / write, VDP status read | - | 4.0 / 2.9, 8.1 | |
| cart read: alone / while the other SH2 reads the cart / reads SDRAM / writes the FB / writes SDRAM | 7.0 (no contention) | 9.1 / 17.4 / 20.7 / 13.0 / 13.0 | |
| SDRAM read, the same five cases | - | 11.2 / 20.0 / 23.3 / 15.6 / 15.6 | |
| frame buffer write, the same five cases | - | 4.8 / 9.0 / 10.9 / 8.1 / 6.2 | |

These are the values "console" uses (`ares/md/m32x/bus-internal.cpp`, with how each one is applied).

### Profiling a game on the console: which timer (8 Nov 2026)

A game's own on-screen profiler is how the console numbers above are read, so its clock has to count on the
console. **The SH2's free-running timer (FRT) does not, in a game built on the usual 32X `crt0.s`:** it sets
TCSR to clear the counter on compare match A with OCRA = 1 (the FRT's output drives the 32X's interrupt
acknowledge), so the counter only ever reads 0 or 1. Jumping Flash V24's profile line read from it was garbage
on the console. ares models the same clear (`ares/component/processor/sh2/sh7604/timer.cpp`). The timing probe's FRT counts
because the probe's start-up code does not set the clear.

What works on both: **the SH2's watchdog timer in interval mode** - write `0xA53F` to `0xFFFFFE80` (WTCSR:
interval mode, on, clock / 8192 = 0.356 ms a tick on NTSC) and read the 8-bit count at `0xFFFFFE81`; it wraps
every 91 ms, so time each part of a frame and take the whole frame from the vertical blank count. The game must
not use the watchdog for anything else. (Jumping Flash CD32X: `jflash/src/render.c` `jf_frt`, the HUD's E / L /
F / A line, from commit `7496a5b`.)

A profile line reads the same in ares with "console" timing and on the console only when both run the same
build: give each console video the build's commit, and rerun that commit in ares.

### Where the console data comes from

Every console number in this section, and every one gathered for the next calibration, with its source.
All were taken on the owner's console (NTSC Sega CD + 32X; RAM cart unless the row says EverDrive).
The repositories are MicroNut99's on GitHub; the videos and photos themselves and the games' data are
not in any repository.

| Source (repository: file, section) | What it measured on the console | How, when | In "console" now? |
|---|---|---|---|
| **CD32X-BootCamp**: `probe/` (`probe/README.md`) | each access kind's cost, by itself and against the other SH2 (the probe table above) | the timing probe V1 disc, a photo of its screen, 28 Oct 2026 | **yes**: every number in `bus-internal.cpp` |
| **OpenLaraCD32X-REV_EDCD**: `README.md` "Frame rate" (v1.4 table), `docs/OPENLARA_CD32X_RELEASE.md` | fps and each stage's ms (logic, scene prep, drawing, waiting for the second SH2) in Caves, Lost Valley, a raptor fight and the T-rex; v1.0-1.3 before and after the screen split | the profiler build (`PROF=1`, v1.4r1), four console videos, 15 Oct 2026 | checked (v1.5): the 29 Oct videos of the rebuilt profiler disc (Caves' start) match ("Calibration against the games") |
| **OpenJazzCD32X-REV**: `OPENJAZZ_CD32X_HANDOFF.md` (rounds J4-J23d), `docs/R7_FRAME_RATE.md`, `docs/CD32X_ADDENDUM_OPENJAZZ.md` | the game's own fps counter, build by build: J14e 3-7, J15 10-13 (Diamondus 12-13), J23 15-22, J23d 25-30 in open places and 12-18 in busy ones; Turtle Terror 1: 11, then 12-13 with the line-table renderer; the R5 and REV EverDrive rows above | console videos, 5-27 Oct 2026 (named by date and time, e.g. `1005261847`) | not yet: the R5 16 MB build could not be rerun in today's ares |
| **HurricanCD32X**: `docs/HURRICAN_CD32X_HANDOFF.md` "B1b on the console", `README.md` | the B1b benchmark part by part (RING 8.1-11.3 fps / 88-122 ms with effects 31.6-36.2 ms; FULL 7.4-8.5 fps with three 32X background layers 85 ms); about 19 clocks per keyed pixel read from the cart; the CD loading 42 KB/s; P1's timing line (the row above); P1b above 15 fps, P2 4-5 fps | B1b videos h2, h3 and h7 (by 10 Oct 2026); P1 a photo | **yes** (v1.5): B1b's numbers set the shared-bus model ("Calibration against the games") |
| **The Sonic CD (2011) port**: `SONICCD_HANDOFF.md`, round S7c3 | the 2011 engine on the SH2 from the cart, drawing off: a steady 30 fps paced (every frame within 16.7-33.3 ms) | a console video (by 15 Oct 2026) | no: reference data (an upper bound for its game logic) |
| **JumpingFlash_CD32X**: `README.md` (the tested-builds table: V23, V24) | fps and triangles with the cart geometry engine (`fpga/jfgeo`) in World 1-1, its bonus stage and World 2-2; the watchdog-timer profile line from the next build on | console videos, 8 Nov 2026 | not yet: the engine's model is on branch `jfgeo-rbf` |
| **RoadRash32X_CD32X**: `docs/33`, `docs/36` | the master SH2's frame part by part by its watchdog timer: the race's rules (and each part of them: the player, the other riders, the police, bumps, the street, the traffic; the near riders' thinking, bike, scenery, moving), the view, waiting for the core, the copy of the core's picture from the cart (run-length words, checked), the send, the dashboard, the frame's work | the v207 timing disc (self-playing; the same on the console and in ares) - console readings to come | ares's column in `docs/36` and below |
| **The manuals**: Sega's 32X hardware manual, Hitachi's SH7604 manual | wait states and the FIFO (32X); the instruction timings (SH-2) | - | the instruction timings (`component/processor/sh2/timing.hpp`) |

The B1b and OpenLara profiler discs are no longer kept; both rebuild from their repositories with
the games' data.

### Road Rash CD32X: the SH2's frame part by part (29 Nov 2026, console readings to come)

Road Rash CD32X's renderer core (`rrfx`, on the EverDrive PRO) draws the race; the master SH2 runs the rules and
copies the core's picture from the cart (run-length words) into the frame buffer. Its v207 timing disc shows,
once a second, each part of the frame measured by the watchdog timer, so a console video and an ares run of the
same disc compare part by part: cart reads (the copy), SDRAM-heavy code (the rules, now with the course's route
in SDRAM), frame buffer writes (the dashboard). ares, `ARES_32X_TIMING=console`, the first three races:

| Part (ms a frame unless said) | ares "console" | console |
|---|---|---|
| frames a second | 19-29 | |
| the rules, all a frame's ticks (R) / one tick | 6.0-10.6 / 3.0-3.5 | |
| the other riders, a tick (US O, µs) | 1,975-2,284 | |
| the view and the unit for the core (V) | 1.4-1.7 | |
| the copy of the picture from the cart (C) | 5.3-15.3 (0-54 % of the lines left as they were) | |
| the send (S) | 0.0-0.3 | |
| the dashboard into the frame buffer (P) | 3.9-15.3 | |
| the frame's work in all (WORK) | 19.9-35.9 | |
| the numbers' own text (TEXT) | 8.5-9.2 | |
| the core's frame (FPGA) | 12-16 | |

How it was run (the disc built with the game's data, not in any repository; `mega-pro.rbf` and its `.ares`
beside the launcher):
```sh
ARES_32X_TIMING=console ares-headless --game RRASH_M30_v207.cue --machine cd32x --bios-us us.bin \
  --ramcart-type everdrive --ramcart-boot EDCD_RRASH_M30_v207.32X --ramcart rr.ram --frames 9000 \
  --screenshot 1800:a.ppm --screenshot 2100:b.ppm   # (a screenshot every 300 frames)
```

### Calibration against the games (v1.5, 29 Oct 2026)

Each game below was rebuilt as it was measured (the build that made the console videos), run in
`ares-headless` at the same place, and its own on-screen profiler read: the same numbers the console
showed. The rebuilt discs are on the owner's PC (`sega\ARES\hwtiming_discs\`, with the games' data -
not in any repository).

| Game, place (console source) | Console | "console" v1.3/v1.4 | **"console" v1.5** | timing off |
|---|---|---|---|---|
| Hurrican B1b, stage 1, RING keyed, load 1 (videos h2, h3, h7): fps | 8.1-11.3 | 6.9-8.3 | **10.8-11.8** | 10.1-14.5 |
| ... frame | 88-122 ms | 120-143 | **84-92** | 69-99 |
| ... effects (FX) | 31.6-36.2 ms | 45.7-49.0 | **34.4-35.3** | 27.8-28.8 |
| ... sprites (SPR) | 4-6.7 ms | 7.9-8.4 | **4.9-6.0** | 3.6-4.9 |
| Hurrican B1b, FULL, sprites off: fps | 7.4-8.5 | 6.2-6.7 | **7.9-9.4** | 8.5-9.9 |
| ... frame | 116-133 ms | 147-161 | **105-126** | 100-117 |
| ... three background layers (BG) | 84.6-85.1 ms | 110-111 | **85.4-86.1** | 77.5-77.8 |
| OpenLara v1.4r1 profiler build (the rebuilt disc), Caves, the snow at the start (videos 1029261349, 1029261350, 29 Oct): fps | 15-19, mostly 15-17 | 13 | **15-17** | 24 |
| ... frame (T) | 50-66 ms, mostly 58-66 | 74 | **59-65** | 41 |
| ... drawing (D) | 33-46 ms, mostly 35-43 | 53 | **41-46** | 25 |
| ... game logic (L) | 4-9 ms | 8 | **5-7** | 3 |
| ... scene preparation (X) | 9-11 ms where ares was measured, 11-18 walking on | 10 | **10** | 7 |
| OpenLara v1.4r1, Caves further in, Lost Valley, fights (videos, 15 Oct): frame | 64-111 ms | - | not rerun (other places) | - |
| The probe's shared-bus lines (photo, 28 Oct): cart read while the other SH2 reads the cart / SDRAM / writes the FB / SDRAM | 17.4 / 20.7 / 13.0 / 13.0 | 16.4 / 19.9 / 12.3 / 12.3 | **16.0 / 19.3 / 12.0 / 12.0** | 7.0 (no contention) |

What the games showed, and what changed:
- **The shared bus.** v1.3's model made every access wait as the probe's do: the probe's loops hammer
  the bus from both SH2s at once, so each access waits for the other SH2's whole access. In Hurrican's B1
  the second SH2 only polls a flag (a few clocks between reads), and the console's numbers sit halfway
  between no waiting at all and "wait half the other's access when it is in one". v1.5 (`cont=3`): when
  both SH2s access back to back (each within 4 clocks of its last access: `cgap=4`), they take turns as
  in the probe; otherwise an access waits half of that (`cmul=0.5`). The probe's lines stay as before.
- **The division unit.** The SH-2's divider takes 39 clocks (Hitachi SH7604 manual); a read of its
  result during a division now waits (`div=39`). OpenLara's Caves and Hurrican's B1 barely use it;
  DOOM's `FixedDiv` does.
- **Tried and left out:** a frame buffer read waiting for the write FIFO to empty (no change in either
  game).
- **OpenLara:** the 15 Oct videos (frame 64-95 ms in Caves) were taken further into the level. Filmed
  again on 29 Oct with the rebuilt profiler disc in the snow at Caves' start - where ares was measured -
  the console shows the same as ares v1.5: frame 58-66 ms (ares 59-65), scene preparation 9-11 ms where
  ares stood (ares 10); ares draws about 5 % slower there (41-46 ms against mostly 35-43).
- **Still open:** Jazz R5 16 MB (the README's Jazz rows) could not be rerun: rebuilt from its commit,
  its common pack no longer loads into the 16 MB cart in today's ares (to look at).

How each was run (`ARES_32X_TIMING=console`, or a key list such as `console`'s with one key changed):
```sh
# Hurrican B1 (RAM cart 4 MB): RING keyed load 1 at start; B = FULL, A = sprites off
ares-headless --game HurricanB1b_REBUILT.cue --machine cd32x --bios-us us.bin --ramcart b1.ram \
  --ramcart-size 4 --frames 7201 --stats --screenshot 6000:b1.ppm
# OpenLara v1.4r1 profiler (RAM cart 4 MB): boots to the title menu in about 140 s (8400 frames);
# save a state there, then from it A (Load Game) and A again (Caves); the profiler is top left
ares-headless --game OpenLaraCD32X_v14r1_PROF.cue --machine cd32x --bios-us us.bin --ramcart ol.ram \
  --ramcart-size 4 --frames 8401 --save-state 8400:title.state
ares-headless --game OpenLaraCD32X_v14r1_PROF.cue --machine cd32x --bios-us us.bin --ramcart ol.ram \
  --ramcart-size 4 --load-state title.state --frames 1501 --press 60:A --press 70: --press 300:A \
  --press 310: --screenshot 1500:ol.ppm
```

### Gate of Thunder CD32X (29 Nov 2026): the EverDrive PRO cart's engine, console timing

The owner's direct captures of GoT v78-v81 (`_D` / `_DS` timing lines, Mega EverDrive PRO with the PC Engine
engine in its FPGA, MD+, no Sega CD) against `ares-headless --machine 32x` with `ARES_32X_TIMING=console`
(v80 `_D`, stage 1, autofire; the master's second in hundredths: P pictures a second, R the picture read from
the cart, S the sprites, L the list and the rest of the drawing):

| | P | R | S | L |
|---|---|---|---|---|
| console, stage 1 (16-47-39, 15-135 s) | 30-46 | 15-44 | 16-27 | 34-45 |
| ares console timing, stage 1 | 30-53 | 19-51 | 12-19 | 28-32 |
| ares, no timing (all GoT runs before 29 Nov) | 55-60 | 23-30 | 12 | 25-30 |

The low-P seconds are high-R seconds in both (console P 29-31 with R 40-57 in stages 1-7; ares P 30 with R 51).
The sprites (frame buffer writes) run ~1.5x long on the console: not yet fitted. GoT's `_DR` line (R's parts:
the cart reads straight, again, the second looks) on the console comes next and goes into this table.
Without `ARES_32X_TIMING` (headless has no menu) a run has none of the console's costs: GoT's scripts set it now.
### The FX ports on the console against ares (26 Nov 2026)

Figures read off the owner's console (his videos of the games' own panels, EverDrive PRO, the cart's FPGA core in use)
next to the same build in `ares-headless` with `ARES_32X_TIMING=console` (v1.5) and the game's cart model. Sources:
Super Hang-On CD32X FX `docs/13`, `docs/14` (MicroNut99/Super-Hang-On-CD32X-FX); OutRun CD32X
`fpga/orfx/FINDINGS.md` (MicroNut99/CannonballCD32X, branch `edcd-14mb`, commit `4b7c3c7`). Where a console figure has no
ares figure beside it, none was recorded.

**What it shows:** ares v1.5 is close for code that runs alone on the master SH2 (OutRun's game tick: within ~10 %).
It is **too fast whenever both SH2s use the cart bus or the frame buffer at once**: the slave's copy of a picture from
the cart, the master's stream to the core while the slave copies, a pass over SDRAM and the frame buffer while the
other SH2 copies. There the console takes **1.3x to 6x** the ares time, and ares' frame rate is no forecast.

| Game, build | What | Console | ares (console timing) | Console / ares |
|---|---|---|---|---|
| OutRun V9-V10 | game tick (Cannonball's C, master SH2, mostly SDRAM/cache) | 17-21 ms | 15-19 ms | **~1.1** |
| OutRun V6 | stream to the core (SEND), master, while the slave copies | 12-23 ms (9.3 ms at 118 words, 23.5 at 2,233) | 11.4 ms | 1.0-2.0 |
| OutRun V7 | SEND after the register loop (`fx_putn`) | 7.8 ms at 228 words, 15.1 at 2,440: 7 ms fixed + 3.3 us a word | 6.3 ms | 1.2-2.4 |
| OutRun V7 | game tick once the slave's copy overlaps it | 22-27 ms | 15-19 ms | ~1.4 |
| OutRun V7-V9 | the race, FPS | **15** | 30 | 0.5 (FPS) |
| OutRun kit 12/13 | plain pictures: the slave's wait for its copy (W.COPY) | 2.5-5.7 ms | 0.9 ms | **2.8-6.3** |
| OutRun kit 12/13 | the same scenes, FPS | 19-20 | 30 | 0.65 (FPS) |
| OutRun V23 | plain pictures (35,840 words) + panel: W.COPY / FPS | 45.2-53.9 ms / 8-9 FPS | - | |
| OutRun V24 | race, ~1 cart word in 10,000 wrong: FPS | 16 / 12 / 9 | 16 / 12 / 9 with `ARES_ORFX_FAULT=pic=10000` | 1.0 (once the faults are modelled) |
| OutRun, no core (`ordbg`) | the whole game on the SH2s: race FPS | **6** (118 ms drawing + 17-18 logic; ~340 ns a cart word) | - | |
| Super Hang-On V21 | race with the picture check (each picture read twice) | FPS 53-60 | FPS 60, copy 11.5 ms | ~1.0-1.1 |
| Super Hang-On V31-V32 | SH2 road smoothing pass (master, SDRAM + frame buffer, 48 lines; the slave plays the sound) | FX **13-29 ms**, MAX 58-66 ms | FX ~10 ms | **1.3-2.9** |
| Super Hang-On V36 | the picture copy, run-length (master, cart -> frame buffer, SDRAM loop) | not read yet (panel off on V36/V37) | C 5.0 ms (8.3 before), FPS 60 | |
| Super Hang-On V23 (lock-up) | panel while frozen | FPS 44, ARC 60, PIC 60 | - | |
| R-Type Leo / Gunforce2 MD+FX V13 (fit 10b) | the picture copy from the M92 core's window (master, primed 8-word lines; SCREEN DIAGS "C") | GF2 **29 ms** for 35,000 words, R-Type **24 ms** for 28,000 (~840 ns a word) | 21 ms / 15 ms for 24,000 (600-625 ns) before `win`; **29 ms / 21 ms with `win=4.7`**; "everdrive" 30 / 21 ms as it is | 1.0 |

**v1.16 (29 Nov 2026): the M92 core's window.** A cart core's window answers slower than the cart's memory (the M92
core fills its two 8-word lines from its SRAM between the core's own accesses). Boards say which reads are the window
(`sh2Window()`; the EverDrive PRO's `m92` model: bank 26 below + 0x40000, once the core runs) and the console timing
charges each of them `win` more clocks (4.7: fitted to the two games above; `ARES_32X_TIMING=...,win=N` to try others,
`stats.winRead` counts them). With it the copy times match the console's, and R-Type Leo's pictures a second drop
to the console's 30 in Area 1 (a copy over a blank's 16.7 ms: two blanks a picture). The **"everdrive"** timing (fitted to
Super Turrican 2 MD+FX's window, from main) gives the same two games 30 / 21 ms with no `win` at all: it is the one to use
for EverDrive PRO FPGA carts; `win` is only in "console", for the probe's plain cart.

What would bring ares closer (none of it done yet): the two SH2s' contention on the cart bus during long copies
(a whole picture read by one SH2 while the other runs from the cart or SDRAM); the frame buffer's write FIFO when the
other SH2 also writes; the EverDrive PRO's cart cycle as the core answers it (Super Hang-On FX kit 17-19 answer each
read in the cycle the 68000 bus allows; ares answers at once). Until then, for an FX port: **plan with the console's
column**, and treat an ares FPS for a scene with a long copy as an upper bound.

### Hurrican CD32X's cart core on the console against ares: CFXTEST 4 (29 Nov 2026)

The cart compositor's console test (BootCamp `cartfx/test`, source at BootCamp `4c22e63`) with Hurrican's core
(`cartfx v4 T5`, the `mega-pro.rbf` Hurrican GB14-GB58 ship with, md5 `240501205f772001cce5eff63103b812`): the owner's
photograph of the console (NTSC Sega CD + 32X, EverDrive PRO, 20 Nov 2026), and **the same file**
(`CFXTEST.32X` md5 `7bf4c231611d3a4d072b734add9cf656`, from his SD card) in `ares-headless` at `main` `de11050` with
`ARES_32X_TIMING=console`, read after 60 s:
`ares-headless --game CFXTEST.32X --machine 32x --ramcart-type everdrive --ramcart ed.ram --frames 3600`.
(ares v1.11 of 16 Nov, with a CFXTEST built from the same source, gave the same copy times.) Source: MicroNut99/hurricancd32x `fpga/DESIGN.md`, with both
pictures in `docs/img/`.

| What | Console | ares (console timing) | Console / ares |
|---|---|---|---|
| **The master SH2 copies a 320 x 192 picture (122,880 bytes) out of the core's window (cart 0x3E0000) into the frame buffer**: 16-bit reads, a 16-bit write each | **38.1 ms**, 14.2 SH2 clocks a byte (28.4 a word read + write) | 25.9 ms, 9.7 (19.4) | **1.47** |
| ... 32-bit reads (`0x22xxxxxx`), two 16-bit writes each | **36.2 ms**, 13.5 a byte (54 a long + 2 writes) | 24.2 ms, 9.0 (36) | **1.50** |
| ... cached 32-bit reads (`0x02xxxxxx`, the cache purged first: a 16-byte line fill every 4 reads) | **28.3 ms**, 10.6 a byte (170 a line + 8 writes) | 23.4 ms, 8.7 (139) | **1.21** |
| The engine's own time per check (its counter 4, x 1.28 us), the 14 checks without UPLOADs | 1.5-24.9 ms | 1.7-27.4 ms | **0.88-0.93** (median 0.91) |
| Check 3 (Jazz's way: 8 UPLOADs of 4,096 words PSRAM -> SRAM before the GO): the SH2's wait from GO to idle minus the engine's counter | **4.1 ms** (10.6 - 6.5, 10.0 - 5.9) | 0 (9.0 - 9.0, 8.1 - 8.1) | - |
| Reads the core did again (its memory read back: the console's access in the same cycle) | PSRAM 35,799, SRAM 49,479 in 34 passes (0 wrong, 0 lost) | 0, 0 | not modelled |
| All 16 composed pictures | RIGHT | RIGHT | |

Line 2 (`R 4`) and the last line's `CMDS / ORPH / Q / ST` show on the console only: the model answers the core's
counters 10-14 with 0, so the test prints `R -` and leaves them out. The stress line's passes and the slave's reads are
not compared (the photograph's time since the start is not known).

**What it shows for the SH2 timing:**
- **The SH2's reads of the EverDrive PRO's cart, answered by its FPGA, are about 1.5x slower on the console than
  ares has them** (word and long reads alike; 1.2x with the cache, where the line fill's burst hides some of it). The
  probe's RAM-cart figures (`CART RD.W` 9.1, `RD.L` 17.4, `LINE` 66.4 clocks) are not the EverDrive's: with the frame
  buffer write in the same loop the console spends about 28 clocks a 16-bit read here. Every EverDrive PRO port that
  reads a core's window with the SH2s (Hurrican's glows, OutRun's `orfx`, Super Hang-On FX) is affected: compare the FX
  ports' table above, where long copies from the cart are 1.3-6x the ares time.
**In ares (29 Nov 2026):**
- **The SH2's reads: use `ARES_32X_TIMING=everdrive`** (fitted the same day to Super Turrican 2 32X MD+FX's console copy
  times, above). CFXTEST 4 is a second check of it, on another core and another game's cart: the copy reads
  **38.0 / 36.6 / 31.2 ms** with "everdrive" against the console's 38.1 / 36.2 / 28.3 (word / long / cached; "console":
  25.9 / 24.2 / 23.4). The cached copy is ~10 % slow there: the EverDrive's line fill is a little quicker than
  "everdrive" has it (`cfill`).
- The cartfx engine: `CARTFX_SPEED` 110 % of the estimate by default (was 120); an UPLOAD (PSRAM -> SRAM) keeps the
  engine busy `CARTFX_UPLOAD_NS` = 125 ns a word (was at once).

CFXTEST 4 again (the same file, read after 20 s, `ARES_32X_TIMING=everdrive`):

| | Console | ares before ("console", speed 120) | **ares now ("everdrive", speed 110, UPLOAD)** |
|---|---|---|---|
| copy, word / long / cached reads | 38.1 / 36.2 / 28.3 ms | 25.9 / 24.2 / 23.4 | **38.0 / 36.6 / 31.2** |
| engine, chip 0, checks 0-7 (ms) | 7.3 8.1 21.6 6.5 9.7 8.7 24.9 1.5 | 7.9 8.7 23.4 9.0 10.9 9.6 27.4 1.7 | **7.3 8.0 21.5 8.2 10.0 8.8 25.1 1.5** |
| check 3: engine / SH2 (chip 0) | 6.5 / 10.6 | 9.0 / 9.0 | **8.2 / 11.4** |
| slowest engine frame | 25.0 | 27.4 | **25.1** |

Left: check 3's engine time (the estimate for Jazz's SRAM tile maps is high: 8.2 against 6.5); the reads the core
does again (not modelled); the cached copy (31.2 against 28.3).

Hurrican's own console readings since P1 (the P1 row in "The data used" is still its only timing line):

| Build | What | Console | ares (console timing) |
|---|---|---|---|
| GB51 (19 Nov 2026, reverted the same day) | stage 9, six of the green tanks lit whole by the core (8,556 of the frame's 12,000 glow pixels read back by the master) | **about 5 fps** (the owner, by eye) | not recorded |
| GB48-GB58 | the 9 stages, 40 s running and shooting each | not read yet: the pause menu's TIMING line on the console is asked for | GB48 22.8 -> 30.0 fps average, GB49 31.7, GB50 25.7 in stage 1 (hurricancd32x `docs/SPEED_GB48.md`, `README.md`) |

### Sapphire CD32X on the console against ares: the two SH2s (29 Nov 2026)

Sapphire CD32X (MicroNut99/Sapphire_CD32X; the cart core fit 4, modelled as `sapx` since v1.16 and known by its SHA-256):
the cart's FPGA runs the PC Engine CD game; the **secondary SH2** turns the PC Engine's background into the Genesis
plane's list and chooses which palettes the 32X draws; the **master SH2** reads that choice and draws the sprites and the
32X cells; the 68000 runs the list. Console: five videos of v42 (owner, 29 Nov; 519 s of play between his STATUS pages,
pictures counted from a 30 fps capture). ares: v43 (v42 and three glitch fixes; the same stage 1 rate as v42 in ares)
through the port's recording `playL` (77,948 PC Engine frames, stages 1-5), `ares-headless --machine cd32x` with the
EverDrive and `SAPX_MASKS` / `SAPX_POKES`. The console's play is not the recording's: the rates compare scenes; LATE and
the re-reads compare the timing.

| What | Console (v42) | ares `console` | ares `everdrive` | Console / everdrive |
|---|---|---|---|---|
| pictures a second, all play | 20.2 | 21.3 | 19.4 | ~1.04 |
| the first stage (the city) | 15.1-19.4 | 21.3 | 20.4 | 0.75-0.95 |
| the forest stage | 20.7-22.4 | 21.0 | 19.1 | 1.1-1.2 |
| the space stage (asteroids, the base) | 14.8-16.6 | 19.9 | 18.7 | 0.8-0.9 |
| **LATE**: pictures in which the master read the palette choice before the secondary had made it | **71 %** (31-108 % by stretch) | 52 % (49-56 % by stage) | 55 % (51-59 %) | **1.29** |
| pictures read twice (the game wrote meanwhile) | 50 % (31-85 %) | 55 % (45-59 %) | 52 % (42-61 %) | ~0.96 |
| PC Engine frames a second (the cart) | 58-61 | 60 | 60 | 1.0 |

**What it shows:** "everdrive" is the closer preset for this cart (overall rate within ~5 %; "console" is ~5 % fast), but
in the busiest scenes the console is still 0.75-0.9x of it, and **the secondary SH2 finishes later against the master on
the console**: LATE 71 % against 55 %. The secondary's job is SDRAM tables, reads of the cart core's window (bank 26: the
VRAM copy, the stamps) and writes to the cart, while the master reads the same window and writes the frame buffer. The
`sapx` window is not an `sh2Window()` (no `win` cost): the next thing to try for this cart is the window's reads at the
cost the M92 window measured, and the secondary's cart reads while the master writes the frame buffer. Sources:
Sapphire_CD32X `docs/115`, `docs/117`.
### Calibration: Metal Slug CD32X with a CPU on the cart (v50 USB log, 10 Nov 2026)

The first game measured on the console by a log instead of a screen: Metal Slug CD32X's USB log disc (its
`docs/15_USBLOG.md`; the stack's command 102) sends, every four pictures, the 32X's vblank count, the pictures and
the sprite strips drawn, out of the Mega EverDrive PRO's USB port. The owner played all six missions on the console
(9,817 records, 39,268 pictures); ares (`ARES_32X_TIMING=console`, this branch, `ARES_EDIO_USB=<file>` for the same
log) ran the same disc's attract for 14,400 frames. The places differ (play against the attract), so the two are
compared by load - the time a picture takes against the strips it draws (the median of each band; a picture's
time comes in whole vblanks):

| Strips a picture | ares ms (pictures) | console ms (pictures) |
|---|---|---|
| 50-74 | 50.0 (1,424) | 50.0 (11,828) |
| 75-99 | 50.0 (100) | 58.4 (12,616) |
| 100-124 | 62.5 (20) | 62.5 (5,896) |
| 125-149 | 62.5 (76) | 62.5 (2,652) |
| 150-174 | 66.7 (72) | 66.7 (184) |
| 0-49 | 21-38 | 38-50 (the console's: play's few-sprite moments; ares': the attract's text screens) |

Where both have pictures the "console" values match the console, so v1.5's keys stay as they are. The console's
lower frame rate in play (median 15-20 pictures a second against the attract's 25 in ares) is the load: play draws
80-130 strips where the attract draws about 60. A same-place comparison (the attract on the console, logged) would
tighten the 75-99 band.

What ares did not show, and the log did: the core's frame copy runs ~3 ms of each vblank on the console, and a take
during it was handed the buffer still being written (the sprite tables changing under the SH2s in every mission);
the model's copy (`neo68k`) was instant. **Modelled now** (this branch, 10 Nov 2026): a go's copy lands word by word
over 3 ms (`ARES_NEO68K_COPY_US=<us>`, 0 = instant as before), `latest` changes when it ends, and command 13 shows it
(bit 10), as `neo_cart.sv` does. With it ares shows the fault: Metal Slug's log disc without the wait (`M3_TAKE_NOWAIT`),
Mission 1's attract, 8,000 frames: 17 records with the tables changing under the SH2s (instant copy: 0). With v50's
wait: 3 (at the boot), and 17.9 pictures a second against 24.8 - the take waits for most of a copy at every picture
(it comes right after a vblank, when the go has just started one). The owner chose to fix it in the core: r18 has three frame buffers
(a go copies into the one neither the SH2s' nor the latest), and the model follows it (`ARES_NEO68K_BUFFERS=2` for r17):
the log disc on it, 0 misread records and 24.9 pictures a second; Metal Slug v51 29.0, as v49.

**Correction (28 Nov 2026):** the copy's clock was the active thread's `clock()`, which the scheduler rebases: a copy
started before a rebase did not end until the next go finished it, so every copy lasted a whole vblank and a wait for
one timed out. The "17.9 pictures a second" for v50's wait above came from that. The copy is now timed by the master
SH2's own cycle count (`m32x.shm.clockNow()`, the recompiler's pending cycles included): v50's wait, v55's take and
v56's all give 15.0 pictures a second in Mission 4 with 0 misreads.

**The copy's length calibrated against the console (29 Nov 2026): 10.3 ms, the new default.** r17 copies a frame as the
lowest-priority user of its SRAM, so the copy on the console is much longer than the 3 ms first assumed. The console's
USB logs (10 Nov, `MetalSlug_Profile/`, the v51 log disc: the take after the flip's vblank, no wait) show a misread
(SCB2-4 read twice, different) in 26 % of Mission 4's pictures (876 of 3,392; Mission 3 24 %, Mission 2 15 %,
Missions 1, 5 and 6 3-9 %). The same take in ares (Metal Slug from s103's vblank 250,000, `-DM3_TAKE_LATE
-DM3_DROPDIAG`, console timing, two buffers) against the copy's length, pictures with a misread:

| ARES_NEO68K_COPY_US | 3000-9000 | 10000 | 10300 | 10500 | 11000 | 12000 |
|---|---|---|---|---|---|---|
| misread pictures | 0 % | 5 % | 25 % | 31 % | 93 % | 100 % |

(The take there falls ~10 ms after the go, so the rate climbs steeply around it; the console's copy varies with the
SRAM's other users, which spreads the same rate over a wider range of lengths - 10.3 ms is the length that gives the
console's Mission 4 rate, not a measured duration.) Metal Slug v58's take (it waits on command 13 at the flip) at
10.3 ms: 0 misreads, 15.0 pictures a second as v51's take, a wait in 155 of 158 pictures, at most 1,507 reads of
command 13, no timeout.

**The SH2's clock in the W = 1 disturbance model** (29 Nov 2026): the SH2's read time is the thread clock plus the
recompiler's cycles not yet stepped (a run of recompiled blocks steps at least 200 SH2 cycles, ~8.7 us, at once;
the model's Window is 1 us). Anything here timing an SH2 against another thread needs the same: `clock()` alone
lags by up to a block run.

### Build commands

The probe disc (in the CD32X BootCamp folder; `EDCD=1` also makes the EverDrive launcher, and the
disc boots both ways):
```sh
cd /mnt/s/KoboPort/sega-toolchain-12.1/sega/CD32X-BootCamp
GAME=probe DISC_NAME=CD32X_PROBE_V1 EDCD=1 bash build.sh 2>&1 | tee build_log.txt
```
Burn `disc/CD32X_PROBE_V1.cue`. For the EverDrive, copy `edboot/EDCD.32X` to the SD card as
`EDCD_PROBE_V1.32X`. Boot it, wait about two seconds and photograph the screen; **A** measures
again.

The same disc in `ares-headless` (built as in "Building" below):
```sh
ares-headless --game CD32X_PROBE_V1.cue --machine cd32x --bios-us us.bin \
  --ramcart probe4.ram --ramcart-size 4 --frames 2410 --screenshot 2400:probe.ppm
ares-headless --game CD32X_PROBE_V1.cue --machine cd32x --bios-us us.bin \
  --ramcart-type everdrive --ramcart-boot EDCD_PROBE_V1.32X --frames 2410 --screenshot 2400:probe_ed.ppm
```
Once the model is merged, the same runs with `ARES_32X_TIMING=console` in front give its numbers.
The model is right when they match the console's.

## Building

Three things build from this repository. Nothing about the RAM cart is chosen at build time:
cart size, cart number and write-protect are all settings, at run time.

| What | Built by | Output |
|---|---|---|
| Windows ares (`ares.exe`) | upstream ares' CMake, `desktop-ui` | `build/desktop-ui/rundir/` |
| Android app (APK) | Gradle, with `android/native` (CMake + NDK) inside it | `android/app/build/outputs/apk/release/app-release.apk` |
| `ares-headless` test tool (Linux) | CMake, `android/native` | `<build dir>/ares-headless` |

GitHub builds the first two on every push to `main` (`.github/workflows/cd32x-windows.yml`,
`.github/workflows/android.yml`) and publishes them as the `cd32x-latest` and `android-latest`
pre-releases. Both workflows can also be started by hand: **Actions → (workflow) → Run workflow**.
Upstream's full build matrix (`push.yml`) only runs by hand in this fork.

### Windows (`ares.exe`)

What GitHub uses, and what works on a Windows PC:

1. Install [MSYS2](https://www.msys2.org/) and open the **MSYS2 CLANG64** shell.
2. Install the tools:
   ```sh
   pacman -S --needed make git cmake ccache ninja mingw-w64-clang-x86_64-clang
   ```
3. Get the source and build:
   ```sh
   git clone https://github.com/MicroNut99/ares_android
   cd ares_android
   cmake --preset windows-ci-mingw-native
   cmake --build build --config RelWithDebInfo
   ```
   The first configure downloads ares' prebuilt Windows dependency bundle (`ares-deps`:
   SDL, librashader, slang shaders, ...), as pinned in `deps.json`.
4. `ares.exe` and its DLLs are in `build/desktop-ui/rundir/`. To make it like the release zip,
   add the folders `Systems\` and `bios\` next to `ares.exe` and put your Sega CD BIOS in
   `bios\` as `bios_CD_U.bin`, `bios_CD_J.bin`, `bios_CD_E.bin`.

CMake switches (`-D<NAME>=<value>` on the configure line; the preset sets the ones marked *):

| Switch | Default | What it does |
|---|---|---|
| `CMAKE_BUILD_TYPE` | `RelWithDebInfo`* | `Release`, `RelWithDebInfo`, `Debug` or `MinSizeRel` |
| `ARES_CORES` | all systems | Which emulators to build, e.g. `-DARES_CORES="md"` for only the Mega Drive family (Genesis, Sega CD, 32X, Sega CD 32X): a much faster build |
| `ARES_BUILD_LOCAL` | `ON` (`OFF`*) | Optimise for the CPU of the PC that builds it (faster there, may not run on older PCs). The release is built with `OFF` |
| `ARES_UNITY_CORES` | `OFF` (`ON`*) | Build each core as one file: faster from scratch, slightly faster emulation, slower rebuilds |
| `ARES_PRECOMPILE_HEADERS` | `OFF` (`ON`*) | Precompile `ares/ares.hpp` |
| `ARES_PROFILE_ACCURACY` | `OFF` | Prefer accuracy over speed in a few places |
| `ARES_ENABLE_CHD` | `ON` | `.chd` disc images (libchdr) |
| `ARES_ENABLE_LIBRASHADER` | `ON` | Video shaders (librashader, slang shaders) |
| `ARES_BUILD_OPTIONAL_TARGETS` | `OFF` (`ON`*) | Also build test programs and tools (`mia`, `mame2bml`, CPU tests) |
| `ARES_BUILD_OFFICIAL` | `OFF` | Official version strings (from the environment variable of the same name) |
| `ARES_SKIP_DEPS` | `OFF` | Don't download the prebuilt dependencies (use your own) |
| `ARES_DEBUG_DEPENDENCIES` | `OFF` | Download the dependencies' source too, for debugging into them |
| `ARES_MINGW_USE_DWARF_SYMBOLS` | `OFF` | DWARF debug symbols for gdb / lldb instead of CodeView |
| `ENABLE_IPO` | `ON` | Link-time optimisation |
| `ENABLE_CCACHE` | `ON` | Use ccache when installed |
| `ARES_COMPILE_DEPRECATION_AS_WARNING` | `OFF` | Deprecation errors become warnings |

Other presets in `CMakePresets.json`: `windows` (Visual Studio 2022 + ClangCL, in `build_vsclang`),
`windows-msvc` (Visual Studio 2022 + MSVC), and the CI variants `windows-ci-cl-native`,
`windows-ci-msvc-native` and the ARM64 cross builds `windows-ci-cl-cross` / `windows-ci-msvc-cross`.

`ares.exe` command-line switches (`ares.exe --help` lists them):

| Switch | What it does |
|---|---|
| `--system "Mega CD 32X" game.cue` | Load a game as a given system, without asking (`"Mega CD"`, `"Mega 32X"`, `"Mega Drive"`, ...) |
| `--setting name=value` | Set a setting for this run only, e.g. `--setting MegaDrive/RAMCartSlot=3` (repeatable; `--dump-all-settings` lists the names) |
| `--settings-file path` | Use another `settings.bml` |
| `--save-state 1`…`9` | Load that save-state slot after the game starts |
| `--fullscreen` / `--pseudofullscreen` | Start full screen / in a borderless window |
| `--kiosk` | Minimal user interface (implies `--no-file-prompt`) |
| `--no-file-prompt` | Don't ask for optional extra files |
| `--shader name` | Video shader to use |
| `--terminal` | Open a console window for log output |
| `--dump-all-settings` | List every setting name and exit |
| `--version`, `--help` | Version string / this list |

The CD32X settings, for `--setting` or `settings.bml`:

| Setting | Values | |
|---|---|---|
| `MegaDrive/RAMCart` | `true` / `false` | RAM cart in the slot for Mega CD 32X games (default `true`) |
| `MegaDrive/RAMCartSlot` | `1`…`9` | Which 16 MB cart: `Systems\RAM Cart 16 MB-<n>.ram` |
| `MegaDrive/RAMCartWriteProtect` | `true` / `false` | The cart's write-protect switch |
| `Input/Defocus` | `Block` / `Allow` / `Pause` | When ares' window loses focus (default `Block`: keeps running) |

Example: start OpenLara on cart 3, full screen:
```bat
ares.exe --system "Mega CD 32X" --setting MegaDrive/RAMCartSlot=3 --fullscreen "C:\Games\OpenLara\CDROMPlayer_cart16_music.cue"
```

### Android (APK)

Needs: JDK 17, the Android SDK (platform 34), NDK **27.2.12479018**, CMake 3.28 or newer, Ninja
and Gradle 8.9 (the repository has no Gradle wrapper: install Gradle, or open `android/` in
Android Studio).

1. Tell Gradle where the SDK and CMake are, in `android/local.properties`:
   ```properties
   sdk.dir=/path/to/Android/Sdk
   cmake.dir=/path/to/cmake        # the folder that holds bin/cmake
   ```
2. Build:
   ```sh
   cd android
   gradle assembleRelease
   ```
3. The APK: `android/app/build/outputs/apk/release/app-release.apk`. Install it with
   `adb install -r app-release.apk`, or copy it to the phone.

Build settings (in `android/app/build.gradle.kts`):

| Setting | Value | |
|---|---|---|
| `applicationId` | `com.micronut99.ares` | |
| `minSdk` / `targetSdk` / `compileSdk` | 26 / 34 / 34 | Android 8.0 or newer (AAudio) |
| `ndkVersion` | `27.2.12479018` | |
| `abiFilters` | `arm64-v8a` | 64-bit ARM phones only. Add `"x86_64"` for the emulator / Chromebooks |
| CMake arguments | `-DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=Release`, `-O3` | the native core is always an optimised build, also in `assembleDebug` |
| `versionCode` / `versionName` | 1 / `148-cd32x-1` | raise `versionCode` for builds that must install over older ones from stores |
| signing | `app/ci-signing.jks` (store and key password `ares-cd32x`, alias `ares`) | a fixed key in the repository, so every build installs over the last one. Use your own key for builds you hand out widely |

Switches of the native build (`android/native/CMakeLists.txt`):

| Switch | Value | |
|---|---|---|
| `ARES_CORES` | `md` (fixed) | only the Mega Drive family is built |
| `ARES_UNITY_CORES` | `ON` (fixed) | |
| `ARES_ENABLE_CHD` | `ON` (fixed) | `.chd` discs |
| `ARES_ANDROID_HARNESS` | `OFF` | `ON` builds `ares-headless` instead (desktop hosts, next section) |

The native build replaces ares' `sourcery` resource tool with `android/native/cmake/sourcery.cmake`
(it runs at configure time, so nothing has to run on the build machine), and builds without
ares' desktop user interface (`hiro`) and drivers (`ruby`).

### `ares-headless` (Linux test tool)

The Android app's core, with no window: it boots a game, presses buttons on a schedule, saves
screenshots and the sound, and prints the 32X COMM registers every second (COMM12 is the CD32X
boot stacks' status: `4B10` = game running). Used to test CD32X discs without a phone.

Needs clang (C++20), CMake 3.22+ and Ninja. No desktop libraries.
```sh
cmake -S android/native -B build-headless -G Ninja -DARES_ANDROID_HARNESS=ON \
      -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
ninja -C build-headless ares-headless
```

Example: OpenLara on a blank 16 MB cart, Start pressed at frame 200, screenshots at 30 s and 2 min:
```sh
build-headless/ares-headless --game CDROMPlayer_cart16_music.cue --bios-us bios_CD_U.bin \
  --ramcart cart16.ram --ramcart-size 16 --frames 7200 --press 200:S --press 210: \
  --screenshot 1800:shot30.ppm --screenshot 7199:shot120.ppm
```

| Switch | What it does |
|---|---|
| `--game file` | The game: `.cue` / `.chd` disc, or `.32x` / `.md` / `.bin` / `.gen` / `.smd` / `.zip` cartridge |
| `--disc file` | A Sega CD disc in the drive as well as a cartridge (Sonic 32X Plus, OpenTyrian + Sega CD) |
| `--machine cd32x\|cd\|32x\|md` | Sega CD 32X + RAM cart / Sega CD / 32X / Genesis. Default: discs are `cd32x`, `.32x` is `32x`, the rest `md` |
| `--bios-us`, `--bios-jp`, `--bios-eu file` | Sega CD BIOS per region |
| `--region NTSC-U\|NTSC-J\|PAL` | Force a region (default: from the game, preferring NTSC-U) |
| `--ramcart file` | The RAM cart's file (created blank if missing, written back at the end) |
| `--ramcart-size 4\|8\|16` | 4 MB cart, or the paged 8 / 16 MB board (default 4) |
| `--ramcart-type pcb\|everdrive` | The MicroNut99 carts (default), or a Mega EverDrive PRO (16 MB) as EDBOOT leaves it |
| `--ramcart-boot EDBOOT.BIN` | EverDrive only: boot this launcher ROM from the EverDrive first; it releases CART_IN and starts the Sega CD BIOS |
| `--save-state frame:file`, `--load-state file` | Save a state at that frame (repeatable) / start from a state |
| `--frames n` | How many video frames to run (60 = 1 second; default 600) |
| `--press frame:buttons` | From that frame on, hold these buttons: `U D L R A B C X Y Z M S` (M = Mode, S = Start); `--press 210:` releases all. Repeatable |
| `--screenshot frame:file.ppm` | Save the picture at that frame. Repeatable |
| `--wav file.wav` | Record the sound (48 kHz stereo) |
| `--home dir` | Where the core keeps its files (Sega CD backup RAM); default `./ares-home/` |
| `--interpreter` | SH-2 interpreter instead of the recompiler (slower) |
