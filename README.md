<img src="https://github.com/ares-emulator/ares/blob/master/ares/ares/resource/logo@2x.png" width="350"/>

[![License: ISC](https://img.shields.io/badge/License-ISC-blue.svg)](https://github.com/higan-emu/ares/blob/master/LICENSE)

> **New in v1.21 (29 Dec 2026):** a **link cable** between two consoles: two ares windows on one computer, or **two
> computers over the network** (Settings → Options → *Link cable*). OutRun CD32X's linked race and DOOM32X_SDFX's co-op
> run on it in ares; the network link has not run between two real computers yet. And the newest cart cores:
> DOOM32X_SDFX's sound core kit 7, DevilutionX_32X_SDFX's up to step 13 (`dvfx5`), OutRun CD32X's kits 15 and 16.
> Details: [README-CD32X.md, "Link cable"](README-CD32X.md#link-cable-two-consoles-in-two-windows).
>
> **New in v1.20 (25 Dec 2026):** the Mega EverDrive PRO's **sound core of DOOM32X_SDFX and OpenLara32X_SDFX at kit 6**:
> 6 effect voices and music **streamed from the SD card in stereo at 44,100 Hz**, no Sega CD. Its `mega-pro.rbf` (kit 3
> to kit 6) is known by its SHA-256: give ares the game's folder as the card and start the `.32x`. Both games run on
> the console with it. Details: [README-CD32X.md, "The sound core"](README-CD32X.md#the-sound-core-of-doom32x_sdfx-and-openlara32x_sdfx-v120-25-dec-2026);
> the built cores and how to use them in a game: [SDCard-DeepStorage](https://github.com/MicroNut99/SDCard-DeepStorage).
>
> **New in v1.18 (22 Dec 2026):** every working branch is in main (Devilution FX, DOOM's sound core, Metal Slug's Neo Geo
> 68000, Road Rash, Tomba 12, Dracula X, Rayman, Jumping Flash, MegaSD), and **SD card controllers for deep SD card
> storage**: the Mega EverDrive PRO's MCU and the new **Mega EverDrive X7** cart (its SD card by SPI, from public notes,
> unproven on a console) - Settings → Options, or `--ramcart-type x7 --sdcard <folder|image>`. The Linux build now comes
> with every update in `cd32x-latest`. Details: [README-CD32X.md, "The SD card"](README-CD32X.md#the-sd-card-controllers-for-deep-storage-v118-22-dec-2026).
>
> **This is ares CD32X**: ares v148 with the Sega CD 32X RAM cart (16 MB, carts 1-9), for
> Windows, Linux and Android. How to use it, how to build it (Windows, Android, and the `ares-headless`
> test tool) and every build and command-line switch: **[README-CD32X.md](README-CD32X.md)**.
> Downloads: the `cd32x-latest` (Windows, Linux) and `android-latest` (Android) releases, and the numbered `cd32x-v*` releases
> (Windows, Linux, Android; v1.13: MD+ plays its music from the SD card; v1.14: Super Hang-On CD32X FX's cart core,
> the EverDrive's SD-card I/O; v1.15: the M92 cart core of R-Type Leo / Gunforce2 32X MD+FX, its game RAM and saves; v1.16: Sapphire CD32X's cart core, `sapx`, and its console timing; v1.17: R-Type Leo / Gunforce2 32X MD+FX play - `m92host` beside ares; v1.18: every branch in main, SD card controllers - the PRO's MCU and the X7's SPI; v1.19: the X7's SD card as the console has it; v1.20: the DOOM32X_SDFX / OpenLara32X_SDFX sound core at kit 6, music streamed from the SD card; v1.21: the link cable - two windows or two computers -, the cart cores of DOOM32X_SDFX kit 7, DevilutionX_32X_SDFX and OutRun CD32X kit 16).
> The Mega EverDrive X7 with a 32X, as measured on the console (ares models its mapper, and from v1.19 its SD card by the registers the console has): **[README-EVERDRIVE-X7.md](README-EVERDRIVE-X7.md)**.
> SEGA CD32X by MicroNut99 2026. The rest of this page is upstream ares' README.

**ares** is a multi-system emulator that began development on October 14th, 2004.
It is a descendant of [higan](https://github.com/higan-emu/higan) and [bsnes](https://github.com/bsnes-emu/bsnes/), and focuses on accuracy and preservation.

It's worth noting that ares takes some uncommon design approaches that essentially trade speed for code clarity. We avoid state machines and bitmasks (when possible). Most cores end up being half the amount of code, but slower. The code is clearer and less spaghettified, especially for systems with lots of processors. C bitfields being non-portable incurs a speedhit. Windows also has a speedhit over Linux due to its ABI needing more instructions to switch contexts.

Official Releases
-----------------

Official releases are available from
[the ares website](https://ares-emu.net).

Nightly Builds
--------------

Automated, untested builds of ares are available for Windows and macOS as a [pre-release](https://github.com/ares-emulator/ares/releases/tag/nightly). 
Only the latest nightly build is kept.

Building ares
-------------

ares supports building on Windows, macOS, and various Linux/BSD distributions. See build instructions for:

* [Windows](https://github.com/ares-emulator/ares/wiki/Build-Instructions-For-Windows)
* [macOS](https://github.com/ares-emulator/ares/wiki/Build-Instructions-For-macOS)
* [Linux](https://github.com/ares-emulator/ares/wiki/Build-Instructions-For-Linux)
* [BSD](https://github.com/ares-emulator/ares/wiki/Build-Instructions-For-BSD)

Command-line options
--------------------

When started from the command-line, ares accepts a few options.

```
Usage: ./ares [options] game(s)

  --help                 Displays available options and exit
  --version              Displays the version string of the application
  --terminal             Create new terminal window (Windows only)
  --fullscreen           Start in full screen mode
  --pseudofullscreen     Start in pseudo full screen mode
  --kiosk                Start in minimal UI mode (implies --no-file-prompt)
  --system system        Specify the system name
  --shader shader        Specify a slang shader to load (requires OpenGL or Metal)
  --setting name=value   Specify a value for a setting
  --dump-all-settings    Show a list of all existing settings and exit
  --no-file-prompt       Do not prompt to load (optional) additional roms (eg: 64DD)
  --settings-file path   Specify a settings file override (settings.bml)
  --save-state slot      Specify a save state slot to load (1-9)
```

The --system option is useful when the system type cannot be auto-detected.
--fullscreen will only have an effect if a game is also passed in argument.

Example:
`ares --system MSX examples.rom --fullscreen`

Specifying multiple games allows for multi-cart support.  For example, to load
the Super GameBoy BIOS and a game in one command (to avoid a file prompt), you 
can do:

`ares "Super GameBoy.sfc" "Super Mario Land.gb"`

The --no-file-prompt option is useful if you wish to launch a game from CLI
without being prompted to load additional roms. For example, some Nintendo 64 
games optionally support 64DD expansion disks, so this option can be used to
suppress the "64DD Disk" file dialog, and assume any secondary content is 
disconnected.

High-level Components
---------------------

* __ares__:       emulator cores and component implementations
* __desktop-ui__: main GUI implementation for this project
* __hiro__:       cross-platform GUI toolkit that utilizes native APIs on supported platforms
* __nall__:       Near's alternative to the C++ standard library
* __ruby__:       interface between a hiro application and platform-specific APIs for emulator video, audio, and input
* __mia__:        internal ROM database and ROM/image loader
* __libco__:      cooperative multithreading library

Contributing
------------

Please join our discord to chat with other ares developers: https://discord.com/invite/gz2quhk2kv
