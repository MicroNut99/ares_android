# m92host - the Irem M92 board for the EverDrive PRO's `m92` model

R-Type Leo 32X MD+FX and Gunforce2 32X MD+FX run MiSTer's M92 core in the cart's FPGA. ares does not run the `.rbf`;
with this library beside it (`m92host.dll` / `libm92host.so`, in the CD32X zips from v1.17) its `m92` model runs the
game itself (`ares/md/cartridge/board/m92fx/m92fx_board.h`, LIVE).

- FBNeo's M92 driver, fetched by `fetch_fbneo.sh` at a pinned commit (never copied into this repository), patched by
  `patch_m92.py` to have the cart's sound board (none: the command goes to the sound log, the answers are those of the
  cart's `m92_sound_cart.sv`). **FBNeo's licence (non-commercial) applies to the built library**; it ships beside it as
  `FBNeo_license.txt`.
- `m92host.cpp` loads the ROMs from the kit's own `.32X` cart file (the cart's PSRAM image) - no ROM set.
- `build.sh <FBNeo> <out> linux|windows`; `m92h_test.cpp` runs it alone (PPM pictures).
- The source of these files is MicroNut99/GunForce232x_CD-FX `tools/m92host` (its docs/27).
- A green run in ares is never a console pass.
