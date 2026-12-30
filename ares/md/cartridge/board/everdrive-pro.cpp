//Mega EverDrive PRO (krikzz) in its extended SSF mode: 16 MB of RAM in 32 banks of 512 KB,
//switched into the eight 512 KB windows of the 4 MB cartridge space.
//
//Checked on a console (Genesis + 32X + Mega EverDrive PRO, CD32X BootCamp edtest, 24 Oct 2026):
//  - the mapper is on for a ROM whose header says "SEGA SSF" (0x100), started from the EverDrive menu;
//  - CTRL0 = 0xa000 (P + W) and 0xe000 (P + X + W) both work: word writes by the 68000, RV = 1;
//  - CTRL1-7 put a bank (1-27 tested) into each window of cart 0x080000-0x3fffff;
//  - the 68000 writes the banks (RV = 1) and reads back what it wrote after all the other banks
//    were switched in and out; both SH2s read the same data at 0x22000000 + the window's offset.
//Checked on a console, 25 Oct 2026 (CD32X BootCamp edw0 and the cartridge boot), and modelled here:
//  - with W = 1, a 68000 write to anything but the cart (work RAM, the VDP, the Sega CD's gate array)
//    disturbs the cart while an SH2 reads it: the SH2's reads come back as zeros at that moment, and
//    words change (edw0: 32d6 read back as 32d5 after a run of 68000 writes).  With W = 0 the SH2
//    reads it perfectly through anything the 68000 does, a change of W itself does no harm, and the
//    68000's own writes with W = 1 are clean while the SH2s stay off the cart (the cartridge boot's
//    copies, with one stack push inside the W = 1 window, work).  Model (disturb(), from the 68000
//    bus): an SH2 read of the cart within 1 us of such a write returns 0 and the word takes the
//    68000's data.  A 68000 write with RV = 1 disturbs nothing here: an SH2 cart read then is garbage
//    anyway (next point).  Not seen on the console: the exact overlap, which word changes - the model is
//    deterministic, not exact.  A launcher that leaves W on fails here as on the console.
//Checked on a console, 26 Oct 2026 (CD32X BootCamp edsave3), and modelled here (answersDuringRV(),
//m32x/bus-internal.cpp):
//  - the EverDrive does NOT hold an SH2 off the cart while the 68000 holds RV = 1, as a real cartridge
//    is held (the 32X stalls its read until RV = 0): it answers, with garbage.  The probe: the slave
//    read window 4 nonstop and the master window 2 between its polls while the 68000 copied 64 x 4 KB
//    blocks with RV = 1 - 965,207 bad of 978K reads, coming back about four times faster than real
//    ones; with the 68000 idle 0 bad of 393K, with RV = 0 4.  OpenLara's passport froze on it (the
//    master SH2 ran garbage it had fetched from the cart during a save).  ares: such a read returns
//    a pseudo-random word (from the address and the SH2's clock: the same in every run) after about a
//    quarter of a cart read's time.  Off with ARES_RV_GARBAGE=0; ARES_RV_LOG=1 prints who read.
//  - the EverDrive menu wipes the PSRAM (banks 0-29) every time it runs (edsave, three runs: markers
//    in banks 0 and 7 gone at every start; bank 31, the battery RAM, kept).  ares: a launcher boot
//    (program.rom) fills banks 0-29 with the pattern before it puts the launcher in, at power-on and
//    at a reset, so every start loads everything again, as on the console.
//  - the 68000 cannot write window 0 (cart 0x000000-0x07ffff) directly with the 32X on: a copy there
//    goes through another window with window 0's bank mapped in (mega-32x.cpp drops the direct write;
//    0x000000-0x0000ff goes to the 32X, as on the console).
//  - W = 0 does write-protect the memory (the probe's pattern was never changed with W off).
//krikzz's own SSF mapper source (github.com/krikzz/MEGA-PRO, fpga/mapper/map_ssf): banks 0-15 and
//16-30 are the two 8 MB PSRAM chips, bank 31 is the backup memory the OS keeps on the SD card
//(a .srm for a ROM whose header declares save RAM); CTRL0 bit 11 #CART, 12 LED, 13 W, 14 X.
//Not checked on a console, so the choices below are guesses: banks 28-31, the C (#CART) and L (LED)
//bits, byte writes to the registers, the state after a console reset, and whether the memory keeps
//its contents across power-off.
//
//Registers (write-only, in /TIME space):
//  0xa130f0      CTRL0  P X W L C . . . . . . R R R R R  - taken only when P (bit 15) is 1
//                P protection, X 32X mode (no effect seen), W write enable, L LED,
//                C #CART: 1 = CART_IN released, the console sees no cartridge (a Mega CD then
//                boots its disc and the cart moves to 0x400000), R the bank in window 0
//  0xa130f2-fe   CTRL1-7  bits 0-4: the bank in window 1-7
//A byte write to 0xa130f1 (the old SRAM switch of Sega's mapper) carries its byte on D8-D15 as
//well, so P is that byte's bit 7: ordinary SRAM switch values are ignored.
//Banks: 31 is the PRO's save RAM (kept on its SD card), 28's first 32 KB is a save area, 30-31 hold
//the EverDrive's own software. Games keep out of 28-31.
//
//Three ways the board is used (pak attributes):
//  - cartridge (mia: "SEGA SSF" and no SRAM entry in the header): the ROM at the start of the memory,
//    booted (CART_IN asserted),
//    W = 0 until the game sets it; bank 31 is the game's save RAM ("save.ram"), the rest is blank;
//  - RAM cart for a Sega CD 32X disc (ramcart, not bootable): the state a launcher ROM leaves
//    (W = 1, C = 1, banks 0-7 in windows 0-7), so the disc boots and finds a 16 MB RAM cart;
//    all 16 MB come from and go back to "ram.cart";
//  - launcher (ramcart, bootable, "program.rom"): as the RAM cart, but the console first boots the
//    launcher ROM from bank 0 (W = 0, C = 0, as the EverDrive menu starts it); the launcher sets
//    the registers and C itself. After a reset the launcher is put back in bank 0, as starting it
//    again from the EverDrive menu would.

//fpga-rayman (merged into main 21 Dec 2026): a custom mega-pro.rbf beside the launcher can add hardware to the cart. With
//ARES_RAYFX=1 this board has Rayman CD32X's compositor (MicroNut99/Rayman_32X_RAM fpga/model/rayfx.h: the reference
//model, the same C) - SH2 reads of cart 0x3E0000-0x3FFFFF go to it once its key is read; off by default (the
//standard EverDrive). A green run here is never a console pass.
//The cart geometry engine of Jumping Flash CD32X (a custom mega-pro.rbf on the console: krikzz's SSF
//mapper plus the engine): the rbf model "jfgeo" (a mega-pro.rbf.ares sidecar saying jfgeo), or ARES_JFGEO=1.  The engine is JumpingFlash_CD32X's reference model,
//fpga/jfgeo/jfgeo.c (copied into jfgeo/; keep the two the same): window 0's fourth 512 KB, cart
//0x180000-0x1fffff, is the engine whatever bank is switched there; jfgeo.h has the register map.
//Timing: a GO makes the frame at once (into the buffer the SH2s are not reading) and the engine
//reports busy for an estimate of the FPGA's time at 50 MHz, from the Verilog in Verilator with the
//console on the cart (fpga/jfgeo/sim/tb_cart.cpp, World 1-1's start view 554k clocks): 12 clocks a
//PSRAM read, 6 an SRAM write, 40 a vertex, 8 a triangle.  Not checked on a console.
namespace JfGeo {
#include "jfgeo/jfgeo.c"
}

struct EverDrivePro : Interface {
  using Interface::Interface;
  //The cart model (the pak's "everdriveModel"): "pro" (the default, everything above) or "x7" - the Mega EverDrive X7
  //(README-EVERDRIVE-X7.md, console 22 Dec 2026): the same extended SSF mapper; no MCU (no FIFO at 0xA130D0, no MD+), no
  //FPGA configuration from the card; the I/O block (the mapper's registers read back 0x0000, the SD card's SPI at
  //0xA130E0-E7) answers the 68000 only with RV = 1; bank 31's upper 256 KB keeps its odd bytes through a reset but not
  //through a power-off. The SD card controller follows the model (sdcard/sdcard.hpp; ARES_SD_CONTROLLER to try another).
  bool x7 = false;
  SdCard sd;
  rfx_t ray;                     //(Rayman CD32X's compositor, fpga-rayman: ARES_RAYFX=1)
  bool rayPresent = false;
  static auto rayCart(void* ctx, u32 addr) -> u8 {
    auto& self = *(EverDrivePro*)ctx;
    u32 word = self.offset((n24)(addr & ~1u)) >> 1;
    n16 w = self.ram[word];
    return addr & 1 ? (u8)w.byte(0) : (u8)w.byte(1);
  }
  Memory::Writable<n16> ram;     //16 MB: bank n is words n << 18 ... (n << 18) + 0x3ffff
  n5 bank[8];                    //the bank in each 512 KB window
  n1 mode32x;                    //X
  n1 writeEnable;                //W
  n1 led;                        //L
  n1 cartOff;                    //C: CART_IN released
  boolean writeProtect;          //the frontend's write-protect switch: no writes, whatever W says
  boolean ramCart;               //"ram.cart" holds all 16 MB
  boolean cdBoot;                //RAM cart use: starts as a launcher left it
  std::vector<u8> program;       //the ROM booted at power-on (cartridge and launcher use)
  //the W = 1 disturbance: when an SH2 read the cart last, and the burst of 68000 writes elsewhere
  u32 sh2Word = 0;               //the word an SH2 read last
  u64 sh2Clock = 0;              //when (Thread::clock units, the same on every thread)
  u64 distFirst = 0, distLast = 0;  //the current burst of disturbing writes (gaps under Window)
  n16 distData = 0;              //the last such write's data
  static constexpr u64 Window = Thread::Second / 1'000'000;  //1 us: a 68000 bus cycle is 0.5 us
  static auto near(u64 a, u64 b) -> bool { return (a > b ? a - b : b - a) <= Window; }

  //Sapphire CD32X's Arcade Card engine (arcade-card-engine.hpp): on with ARES_ACE=1, as a cart whose
  //mega-pro.rbf is Sapphire's (krikzz's SSF mapper + the engine in cart 0x1C0000-0x1FFFFF)
  ArcadeCardEngine ace;
  boolean aceOn;
  SapphireCells cells;   //(Sapphire docs/29: ARES_CELLS, a test model of the FPGA's cell store)
  SapphireHuc huc;       //(Sapphire docs/40: ARES_HUCHOST, the cart CPU's stand-in writing the FIFO live)

  static constexpr u32 SaveBank = 31;

  //The cart's FPGA configuration, mega-pro.rbf (7 Nov 2026, Metal Slug CD32X docs/14 and fpga/README_FOR_AI.md):
  //the EverDrive menu loads the file of that name from the folder of the ROM it starts - a CD32X launcher
  //(EDCD_*.32X) included - into the FPGA instead of its built-in mapper (krikzz/mega-ed-pub fpga/README.md;
  //console, 7 Nov 2026: Metal Slug v46 boots with krikzz's map_ssf beside its launcher).  The frontends put
  //that file in the pak as "mega-pro.rbf" (and a "mega-pro.rbf.ares" beside it, a line naming the model,
  //for a configuration of our own).  ares does not run a bitstream: it knows each configuration by its
  //SHA-256 and models what that configuration is.  Off with ARES_RBF=0 (the file is ignored).
  string rbfParams;       //the sidecar's whole line (the model's parameters)
  string rbfModel;        //"" (no file: the built-in SSF mapper), "ssf", or what it was found to be

  //"neo68k" (Metal Slug CD32X docs/14, fpga/rtl/neo_core.sv): the Neo Geo's 68000 on the cart, running SNK's
  //program for the SH2s, which only draw.  ares's 68000 as the cart's thread at 12 MHz; around it the Neo Geo's
  //memory map as neo_core.sv has it (the port's recomp/ng.c, lockstep-checked against FBNeo), the I/O ports as the
  //32X port's ng_game.c answers them.  Its memories: work RAM, VRAM, palette, backup RAM inside (the FPGA's own
  //SRAM); the program ROM (2 MB), the BIOS (128 KB) and the boot block (make_boot.py) in the image's banks, named in
  //mega-pro.rbf.ares ("neo68k prog=<bank> bios=<bank> boot=<bank> window=<bank>").  Reset: the vectors and the
  //state from the boot block (0xE00000) until it writes 0xEFFFFE.
  //The SH2s' window (bank `window`, never 31; protocol v2, Metal Slug docs/14): reads of 0x00000-0x12fff and
  //0x13000-0x25fff are the two frame buffers (VRAM 0x11000, then the palette bank in use 0x2000), copied at each
  //vblank into the one the SH2s have not taken; 0x30000-0x3ffff the work RAM, live; 0x40000-0x7ffff commands - a
  //read of word k = (offset - 0x40000) / 2 is command k >> 12 with the value k & 0xfff, the word read back its answer:
  //  0 status: the frames run | the latest buffer in bit 15      1 pad 1 (0x300000)      2 pad 2 (0x340000)
  //  3 start / select (0x380000)      4 coins (0x320001)      5 go: the frame copied, the vblank interrupt raised
  //  6 the next sound command (0x8000 | it; 0 none)      7 control (bit 0 run, bit 1 reset)
  //  8 / 9 a work RAM address, its low 12 / high 4 bits      10 the byte written there
  //  11 take: the latest frame buffer is the SH2s' until the next take - answers its number (0 / 1) | the frame << 1
  struct Neo68k : M68000 {
    EverDrivePro& ed;
    Neo68k(EverDrivePro& e) : ed(e) {}
    u32 progBank = 20, biosBank = 24, bootBank = 25, window = 27;
    //the packed form (Metal Slug's image, docs/14): the program ROM and the BIOS as make_m3_data.py part 0 packs
    //them, read through its page table (part 1); the boot block and the window by byte offset / cart address
    bool packed = false;
    u32 romOff = 0, tableOff = 0, spillOff = 0, bootOff = ~0u, windowAddr = 0;   //(windowAddr 0: the bank `window`)
    u32 protocol = 2;                                  //3: the window is 0x38000 bytes (docs/14)
    u8  wram[0x10000], pal[2][0x2000], nv[0x10000];
    u16 vram[0x8800], snapVram[3][0x8800];
    u8  snapPal2[3][0x2000];
    u32 latest = 0, taken = 1, snapFrame[3] = {0, 0, 0}, snapSpr[3] = {0, 0, 0}, pokeAddr = 0;
    //three frame buffers (neo_cart.sv r18, 10 Nov 2026): a go copies into the one that is neither the SH2s' (taken) nor
    //the latest; the window's two slots show a physical buffer each (slotBuf), a take puts the latest into the slot the
    //SH2s are not reading and answers that slot. ARES_NEO68K_BUFFERS=2: r17's two (a copy into ~taken, the slot = it)
    u32 slot = 1, slotBuf[2] = {0, 1};
    auto buffers() -> u32 { static u32 n = 0; if(!n) { auto e = getenv("ARES_NEO68K_BUFFERS"); n = e && atoi(e) == 2 ? 2 : 3; } return n; }
    //the go's copy takes time, as neo_cart.sv's does (38,912 words, ~3 ms; console, Metal Slug's USB log 10 Nov 2026:
    //a take during it was handed the buffer still being written). The words land in order over copyLen; latest
    //changes when the copy ends; command 13 shows it (cst, bit 10). ARES_NEO68K_COPY_US=<us> (default 10300, the console's -
    //README-CD32X.md, 29 Nov 2026; 0: instant)
    u16 copyVram[0x8800]; u8 copyPal[0x2000];
    bool copying = false; u32 copyBuf = 0, copyDone = 0; u64 copyStart = 0, copyLen = 0;
    static constexpr u32 CopyWords = 0x8800 + 0x1000;
    //the master SH2's cycles since power-on (monotonic). Was the active thread's clock(), which the scheduler rebases:
    //a copy started before a rebase then never ended (28 Nov 2026: "now" below its start until the next go finished
    //it - a 3 ms copy lasted a whole vblank, and a wait for it timed out at every picture)
    auto clockNow() -> u64 { return m32x.shm.clockNow(); }
    auto copyTo(u32 n) -> void {                      //the words up to n written into the buffer
      for(; copyDone < n; copyDone++) {
        u32 w = copyDone;
        if(w < 0x8800) snapVram[copyBuf][w] = copyVram[w];
        else { u32 i = (w - 0x8800) * 2; snapPal2[copyBuf][i] = copyPal[i]; snapPal2[copyBuf][i + 1] = copyPal[i + 1]; }
      }
    }
    auto settle() -> void {                           //the copy as far as it has come by now
      if(!copying) return;
      u64 now = clockNow();
      u64 el = now > copyStart ? now - copyStart : 0;
      if(el >= copyLen) { copyTo(CopyWords); copying = false; latest = copyBuf; return; }
      copyTo((u32)(el * CopyWords / copyLen));
    }
    bool boot = true, biosVectors = true, palBank = false, sramWritable = false, shadow = false, vramBank = false;
    u16 vramPtr = 0, vramMod = 0, irqCtl = 0;
    bool run = false, irqPending = false;
    //(Metal Slug CD32X, 9 Nov 2026: as the console's core, fpga/rtl/neo_cart.sv - off until the key, command 7 with 3
    // then command 7 with 0: until then every read of the window is the cart's PSRAM, as map_ssf's; and the core's
    // state for the console diagnostic, commands 13-15)
    bool on = false, key1 = false;
    u8 dgGo = 0, dgDrop = 0;
    u32 frames = 0, vblanks = 0, sprFrame = 0, animTimer = 0;
    u8 p1 = 0xff, p2 = 0xff, status = 0xff, coin = 0x1f;
    s32 soundLast = -1;
    std::deque<u8> sound;

    auto psram(u32 bank, u32 offset) -> n16 { return ed.ram[(bank << 18) + (offset >> 1)]; }
    auto phys(u32 byteOffset) -> n16 { return ed.ram[(byteOffset >> 1) & 0x7fffff]; }
    auto packedRead(u32 a) -> n16 {                 //a 68000 address through the page table (program ROM, BIOS)
      u16 e = phys(tableOff + 2 * (a >> 16 & 0xff));
      if(e == 0xffff) return 0xffff;
      u32 base = e & 0x8000 ? spillOff : romOff;
      return phys(base + ((e & 0x7fff) + (a >> 12 & 15)) * 4096 + (a & 0xffe));
    }
    auto rom16(u32 a) -> n16 {                      //the program ROM: P1 at 0x000000, P2 at 0x200000
      if(packed) return packedRead(a);
      if(a < 0x100000) return psram(progBank, a);
      return psram(progBank, 0x100000 + (a & 0xfffff));
    }
    auto bios16(u32 a) -> n16 { return packed ? packedRead(0xc00000 | (a & 0x1ffff)) : psram(biosBank, a & 0x1ffff); }
    auto boot16(u32 a) -> n16 { return bootOff != ~0u ? phys(bootOff + (a & 0xffffe)) : psram(bootBank, a & 0x7ffff); }
    auto vecBios(u32 a) -> n16 { return a < 0x80 ? bios16(a) : rom16(a); }      //BIOS 0-0x7f, ROM 0x80-0x3ff
    auto vecBiosRom(u32 a) -> n16 { return a < 0x80 ? rom16(a) : bios16(a); }   //ROM 0-0x7f, BIOS above

    auto ioRead(u32 a) -> u8 {                       //ng_game.c ng_io_read, a byte
      switch(a & 0xff00ff) {
      case 0x300000: return p1;
      case 0x300001: return 0xff;
      case 0x300081: return 0xbf;
      case 0x320000: if(soundLast == 1) { soundLast = -1; return 1; } return 0;
      case 0x320001: return (coin & 0x3f) | ((vblanks >> 1) & 1) << 6;
      case 0x340000: return p2;
      case 0x380000: return status;
      }
      return 0xff;
    }
    auto lspcRead(u32 a) -> n16 {
      switch(a & 6) {
      case 0: case 2: { u32 i = (u32)vramBank * 0x8000 + (vramPtr >> 1); return i < 0x8800 ? vram[i] : (u16)0; }
      case 4: return (u16)(vramMod >> 1);
      default: return 0xf800 | (sprFrame & 7);
      }
    }
    auto read(n1 upper, n1 lower, n24 address, n16 data = 0) -> n16 override {
      u32 a = address;
      switch(a >> 20) {
      case 0x0: if(boot && a < 8) return boot16(a);
                if(biosVectors && a < 0x400) return vecBios(a);
                return rom16(a);
      case 0x2: return rom16(a);
      case 0x1: return wram[a & 0xffff] << 8 | wram[(a + 1) & 0xffff];
      case 0x3:
        if((a & 0xfe0000) == 0x3c0000) return lspcRead(a);
        return ioRead(a) << 8 | ioRead(a + 1);
      case 0x4: case 0x5: case 0x6: case 0x7: {
        u8* p = pal[(a & 0x3fe000) == 0 ? palBank : 0];
        return p[a & 0x1fff] << 8 | p[(a + 1) & 0x1fff];
      }
      case 0xc: if(biosVectors && (a & 0xfffff) < 0x400) return vecBiosRom(a & 0x3ff);
                return bios16(a);
      case 0xd: return nv[a & 0xffff] << 8 | nv[(a + 1) & 0xffff];
      case 0xe: return boot16(a);
      }
      return 0xffff;
    }
    auto vramWrite(u32 reg, u16 v) -> void {
      switch(reg & 14) {
      case 0: vramPtr = v << 1; vramBank = v >> 15; break;
      case 2: { u32 i = (u32)vramBank * 0x8000 + (vramPtr >> 1); if(i < 0x8800) vram[i] = v; vramPtr += vramMod; break; }
      case 4: vramMod = v << 1; break;
      case 6: irqCtl = v; break;
      }
    }
    auto ioWrite8(u32 a, u8 v) -> void {
      switch(a & 0xff0000) {
      case 0x320000:
        if(a & 1) break;
        if(sound.size() < 256) sound.push_back(v);
        soundLast = v;
        break;
      case 0x3a0000:
        switch(a & 0x1f) {
        case 0x01: shadow = 0; break;        case 0x11: shadow = 1; break;
        case 0x03: biosVectors = 1; break;   case 0x13: biosVectors = 0; break;
        case 0x0d: sramWritable = 0; break;  case 0x1d: sramWritable = 1; break;
        case 0x0f: palBank = 1; break;       case 0x1f: palBank = 0; break;
        }
        break;
      }
    }
    auto write(n1 upper, n1 lower, n24 address, n16 data) -> void override {
      u32 a = address;
      if((a & ~1u) == 0xeffffe) { boot = false; return; }
      switch(a >> 20) {
      case 0x1:
        if(upper) wram[a & 0xffff] = data.byte(1);
        if(lower) wram[(a + 1) & 0xffff] = data.byte(0);
        return;
      case 0x3:
        if((a & 0xfe0000) == 0x3c0000) {
          if(upper && lower) vramWrite(a, data);
          else if(upper) vramWrite(a, data.byte(1) * 0x101);
          return;
        }
        if(upper) ioWrite8(a, data.byte(1));
        if(lower) ioWrite8(a + 1, data.byte(0));
        return;
      case 0x4: case 0x5: case 0x6: case 0x7:
        if(upper) pal[palBank][a & 0x1fff] = data.byte(1);
        if(lower) pal[palBank][(a + 1) & 0x1fff] = data.byte(0);
        return;
      case 0xd:
        if(!sramWritable) return;
        if(upper) nv[a & 0xffff] = data.byte(1);
        if(lower) nv[(a + 1) & 0xffff] = data.byte(0);
        return;
      }
    }
    auto idle(u32 clocks) -> void override { ed.step(clocks); }
    auto wait(u32 clocks) -> void override { ed.step(clocks); }

    auto reset() -> void {
      memory::fill<u8>(wram, sizeof wram, 0); memory::fill<u8>(nv, sizeof nv, 0);
      memory::fill<u8>(&pal[0][0], sizeof pal, 0); memory::fill<u16>(vram, 0x8800, 0);
      boot = true; biosVectors = true; palBank = false; sramWritable = false; shadow = false;
      vramBank = false; vramPtr = 0; vramMod = 0; irqCtl = 0;
      irqPending = false; frames = 0; vblanks = 0; sprFrame = 0; animTimer = 0; soundLast = -1; sound.clear();
      copying = false; latest = 0;                   //(the core: the copier idle, latest 0)
      M68000::power();
      r.a[7] = read(1, 1, 0) << 16 | read(1, 1, 2);
      r.pc   = read(1, 1, 4) << 16 | read(1, 1, 6);
      prefetch(); prefetch();
    }
    bool resetPending = true;                         //(the reset runs on the cart's own thread: main())
    auto main() -> void {
      if(resetPending) { resetPending = false; reset(); dgGo = 0; dgDrop = 0; }
      if(!run) return ed.step(64);
      if(irqPending && r.i < 1) { irqPending = false; return interrupt(Vector::Level1, 1); }
      instructions++;
      instruction();
    }
    u32 instructions = 0;
    auto go() -> void {                               //the frame: copied for the SH2s, then the vblank
      dgGo++;
      if(boot || !run) { dgDrop++; return; }          //(still booting: the machine is not there yet)
      if(auto f = getenv("ARES_NEO68K_DUMP")) {        //<file>: the work RAM at the first 64 vblanks, 64 KB each
        static FILE* fp; static u32 n; if(!fp) fp = fopen(f, "wb");
        if(fp && n++ < 64) { fwrite(wram, 1, 0x10000, fp); fflush(fp); }
      }
      if(getenv("ARES_NEO_TRACE")) { static u32 n; if(n++ < 14) print("[neo68k] go ", frames, ": ", instructions, " instructions since, pc ", hex(r.pc, 6L), " i ", (u32)r.i, " stop ", (u32)r.stop, " pending ", (u32)irqPending, " clock ", ed.cartridge->clock(), "\n"); instructions = 0; }
      //ARES_NEO68K_CRCS=<game.crcs> (the port's PC build, host_game --crcs: the same start, the same answers to the
      //I/O ports): each vblank's VRAM (the part the 32X keeps) against it, in order
      if(auto f = getenv("ARES_NEO68K_CRCS")) {
        static std::vector<u8> d; static u32 v, bad, good;
        if(d.empty()) d = nall::file::read(f);
        if(8 * v + 8 <= d.size()) {
          u8 vb[0x6a40 * 2]; u32 k = 0;
          static const u32 from[3] = {0, 0x7000, 0x8000}, to[3] = {0x5f40, 0x7500, 0x8600};
          for(u32 r : range(3)) for(u32 w = from[r]; w < to[r]; w++) { vb[k++] = vram[w] >> 8; vb[k++] = vram[w]; }
          u32 cv = Hash::CRC32({vb, k}).value();
          u32 want = d[8 * v + 4] | d[8 * v + 5] << 8 | d[8 * v + 6] << 16 | (u32)d[8 * v + 7] << 24;
          if(cv == want) { if(++good % 300 == 0) print("[neo68k] vblank ", v, ": the VRAM as the PC build's (", good, " so far)\n"); }
          else if(bad++ < 10) {
            s32 at = -1;
            for(u32 j = 0; 8 * j + 8 <= d.size() && j < v + 400; j++)
              if((d[8 * j + 4] | d[8 * j + 5] << 8 | d[8 * j + 6] << 16 | (u32)d[8 * j + 7] << 24) == cv) { at = j; break; }
            print("[neo68k] vblank ", v, ": the VRAM differs from the PC build's (it is the PC's vblank ", at, ")\n");
          }
          v++;
        }
      }
      //ARES_NEO68K_CHECK=<run.lock> (ms_record --lock, the state the boot block was made from): each vblank's work
      //RAM, VRAM and palette against FBNeo's frame ends, in order (a check of the model, not of the game)
      if(auto lock = getenv("ARES_NEO68K_CHECK")) {
        static std::vector<std::array<u32, 4>> ends; static u32 next, bad;
        if(ends.empty()) {
          auto d = nall::file::read(lock);
          u32 p = 38 * 4 + 0x10000 + 0x11000 + 0x4000 + 0x10000 + 0x20000 + 0x400;
          auto w = [&](u32 i) { return (u32)d[p + 4 * i] | d[p + 4 * i + 1] << 8 | d[p + 4 * i + 2] << 16 | (u32)d[p + 4 * i + 3] << 24; };
          for(u32 i = 0; p + 4 * i < d.size(); ) {
            u32 t = w(i);
            if(t == 3) ends.push_back({w(i + 3), w(i + 4), w(i + 5), w(i + 6)});
            i += t == 3 ? 7 : 5;
          }
          print("[neo68k] check: ", ends.size(), " frame ends from ", lock, "\n");
        }
        if(next < ends.size()) {
          u8 vb[0x11000]; for(u32 i : range(0x8800)) { vb[2 * i] = vram[i] >> 8; vb[2 * i + 1] = vram[i]; }
          u32 cr = Hash::CRC32({wram, 0x10000}).value(), cv = Hash::CRC32({vb, 0x11000}).value(), cp = Hash::CRC32({pal[palBank], 0x2000}).value();
          auto& e = ends[next++];
          bool same = cr == e[1] && cv == e[2] && cp == e[3];
          if(!same && bad++ < 10) print("[neo68k] frame ", e[0], ": ", cr != e[1] ? "work RAM " : "", cv != e[2] ? "VRAM " : "", cp != e[3] ? "palette " : "", "differ\n");
          if(same && e[0] % 60 == 0) print("[neo68k] frame ", e[0], ": the same\n");
        }
      }
      settle();
      if(copying) { copyTo(CopyWords); copying = false; latest = copyBuf; }   //(a go during a copy: the core starts the
                                                                              // next when it ends - here at once)
      u32 b = taken ^ 1;                              //the buffer the SH2s are not drawing from (r17)
      if(buffers() == 3) {                            //r18: neither theirs nor the latest - nor, if two are free, the
        b = 3;                                        // one the other slot shows
        for(u32 p : range(3)) if(p != taken && p != latest && p != slotBuf[slot ^ 1]) { b = p; break; }
        if(b == 3) for(u32 p : range(3)) if(p != taken && p != latest) { b = p; break; }
      }
      static s64 us = -1;
      if(us < 0) { auto e = getenv("ARES_NEO68K_COPY_US"); us = e ? atoi(e) : 10300; }
      snapFrame[b] = frames; snapSpr[b] = sprFrame;
      if(us == 0) {
        memory::copy<u16>(snapVram[b], vram, 0x8800);
        memory::copy<u8>(snapPal2[b], pal[palBank], 0x2000);
        latest = b;
      } else {                                        //the state at the go (the core's writes wait meanwhile), landing
        memory::copy<u16>(copyVram, vram, 0x8800);    // word by word
        memory::copy<u8>(copyPal, pal[palBank], 0x2000);
        copying = true; copyBuf = b; copyDone = 0; copyStart = clockNow(); copyLen = 23'011'360ull * (u64)us / 1'000'000;
      }
      if(!(irqCtl & 8) && animTimer++ >= (u32)(irqCtl >> 8)) { animTimer = 0; sprFrame++; }
      vblanks++; frames++;
      irqPending = true;
    }
    //a read of the SH2s' window (o: the offset in the bank)
    auto windowRead(u32 o) -> n16 {
      if(getenv("ARES_NEO_TRACE")) { static u32 n; if(n++ < 40) print("[neo68k] window read ", hex(o, 5L), " run ", (u32)run, " pc ", hex(r.pc, 6L), "\n"); }
      settle();
      if(o < 0x26000) {
        u32 b = o >= 0x13000, i = o - 0x13000 * b;
        b = buffers() == 3 ? slotBuf[b] : b;
        if(i < 0x11000) return snapVram[b][i >> 1];
        i -= 0x11000; return snapPal2[b][i] << 8 | snapPal2[b][i + 1];
      }
      u32 ramAt = protocol == 3 ? 0x26000 : 0x30000, cmdAt = protocol == 3 ? 0x36000 : 0x40000;
      if(o >= ramAt && o < ramAt + 0x10000) { u32 i = o - ramAt; return wram[i] << 8 | wram[(i + 1) & 0xffff]; }
      if(o >= cmdAt && o < (protocol == 3 ? 0x38000u : 0x80000u)) {
        u32 k = (o - cmdAt) >> 1, cmd = protocol == 3 ? k >> 8 : k >> 12, val = protocol == 3 ? k & 0xff : k & 0xfff;
        switch(cmd) {
        case 0: return (u16)(frames & 0x7fff) | (latest & 1) << 15;
        case 1: p1 = val; return 0;
        case 2: p2 = val; return 0;
        case 3: status = val; return 0;
        case 4: coin = val; return 0;
        case 5: go(); return (u16)frames;
        case 6: if(sound.empty()) return 0; { u8 c = sound.front(); sound.pop_front(); return 0x8000 | c; }
        case 7: if(val & 2) resetPending = true; run = val & 1; return 0;
        case 8: pokeAddr = protocol == 3 ? (pokeAddr & 0xff00) | val : (pokeAddr & 0xf000) | val; return 0;
        case 9: pokeAddr = protocol == 3 ? (pokeAddr & 0x00ff) | val << 8 : (pokeAddr & 0x0fff) | (val & 0xf) << 12; return 0;
        case 10: wram[pokeAddr & 0xffff] = val; return 0;
        case 11:
          if(buffers() == 2) { taken = latest; return (u16)(taken | (snapFrame[taken] & 0x7fff) << 1); }
          taken = latest; slot ^= 1; slotBuf[slot] = latest;
          return (u16)(slot | (snapFrame[taken] & 0x7fff) << 1);
        case 12: return (u16)(snapSpr[taken] & 0xff);   // the sprite auto-animation counter, as the taken buffer saw it
        //the console diagnostic (neo_cart.sv): 13 the state - the loader at RUN (4) once the reset ran, the copier and the
        //memory engine idle, run, boot_ok, irq pending, the boot flag, 1; 14 the gos taken / dropped since the reset;
        //15 the core's address, bits 23-8 (the model: its PC)
        case 13: return (u16)((resetPending ? 1 : 4) << 13 | (u32)copying << 10 | (u32)run << 5 | (u32)!resetPending << 4 | (u32)irqPending << 3 | (u32)boot << 2 | 1);
        case 14: return (u16)(dgGo << 8 | dgDrop);
        case 15: return (u16)(r.pc >> 8);
        }
      }
      return 0xffff;
    }
  };
  maybe<Neo68k&> neoRef;
  std::unique_ptr<Neo68k> neo;

  struct RbfKnown { const char* sha256; const char* name; const char* model; };
  static constexpr RbfKnown rbfKnown[] = {
    //DevilutionCD32X FX step 10 (FX_14.md section 7, 22 Dec 2026): the sound core's kit 2 (the interpolation filter)
    //DevilutionX_32X_SDFX step 12 (FX_30.md, the owner's fit of 27 Dec 2026): step 11 + the lights' core
    {"19eed24b207b799e46a2013b4c58cbf3d0ee35c312f3e12508e0642663beff64", "DevilutionX_32X_SDFX DVFX39 (renderer + sound core kit 3 + the lights' core; step 12)", "dvfx4"},
    {"bdac3f4c9569421563b2cf02e03b45157443d2866f08d0b6865be5a88f1ce1c4", "DevilutionX_32X_SDFX DVFX42 (step 12 + the store: 256 KB of the SRAM the SH2s write a byte a read; step 13)", "dvfx5"},
    {"3ed9c6df7a8ccb4fc1660cfd9b1d8391e95e1093579e37fcf312a9b0c216fab4", "DevilutionCD32X FX DVFX22 (renderer + sound core kit 3: the music stream; step 11)", "dvfx3"},
    {"a38eafb45c4a21c61de08d46db4ea6cbfc4308a8dbad04abe038dae2b03c53f6", "DevilutionCD32X FX DVFX12c (renderer + sound effects, kit 2)", "dvfx2"},
    //the DOOM32X_SDFX / OpenLara32X_SDFX sound core (fpga/doomsfx; the built files: MicroNut99/SDCard-DeepStorage rbf/),
    //the owner's Quartus builds: kit 3 (DOOM V11-V15), kit 4 (OpenLara V3), kit 5 (DOOM V17), kit 6 (DOOM V18 / V19,
    //OpenLara V4). One model, at kit 6: it plays what the older kits play, and says kit 6 to the game
    {"feb7d9f9179366bbfb7c1fdfd6db99ece0812e72059d299e6997b0ba10878ff4", "the DOOM32X_SDFX sound core, kit 3 (mono music)", "doomsfx"},
    {"1c63156d043a3ce863e36defc320469e926709f63f8fcbb903e8599ee7e9f7b7", "the DOOM32X_SDFX sound core, kit 4 (stereo music)", "doomsfx"},
    {"3ace00742d98dd52fb7c3c52e953ec87a93bc679358534743595bf7f0efe0ae3", "the DOOM32X_SDFX sound core, kit 5 (the music streamed)", "doomsfx"},
    {"8e8b3fa6978d98002399b319a649a8d30595c5281f6554931d058a1daa821e7c", "the DOOM32X_SDFX sound core, kit 6 (the music streamed at 44,100 Hz)", "doomsfx"},
    {"10c8316ce744b5693794e566344bef5fd885172184bd32af563e587a104e3544", "the DOOM32X_SDFX sound core, kit 7 (8-bit music codes)", "doomsfx"},
    //DevilutionCD32X FX step 9 (FX_14.md, the owner's Quartus 25.1 Lite, 21 Dec 2026): the renderer and the sound core
    {"759c58ed126139663f25134892d238a92c503ad4d0a68c1797bc6620a7428ec1", "DevilutionCD32X FX DVFX12 (renderer + sound effects)", "dvfx2"},
    //krikzz/mega-ed-pub 7064f45, fpga/fpga_pro/*/output_files/mega-pro.rbf (MIT); map_ssf also built
    //byte-identical with Quartus 25.1std Lite on the owner's PC (Metal Slug docs/14)
    {"00bb72f427bcc35ba7486386a9f65cdce6ce9089981716e0f386fb8563946327", "krikzz map_ssf (the extended SSF mapper)", "ssf"},
    {"6c239eb96f07806e560868a11002076ca5124b693d0385ac1d50b943022438da", "krikzz map_smd (the plain Genesis mapper)", ""},
    {"dc856c994b6f677d92c56e0fdae26e7b3c0d9d12fb53ec744f7d2305712dfc02", "krikzz map_smd_cd (Genesis mapper, MD+)", ""},
    {"d1616d7617932b409c01605f12344af275fec8c25b0a69eca50c20aaef137b75", "krikzz map_svp (Virtua Racing's SVP)", ""},
    {"82df47ae5e547e9ab496dd64e04a072bbeb976b35369a61c79123cac8bc8b5a2", "krikzz map_mcd (the Mega-CD core)", ""},
    {"ca5c1423c347d1ef7279362ac30905f1d9cca272a0b5181a1c7416af563caa80", "krikzz SE (the simplified mapper)", ""},
    //the CD32X cart compositor (CD32X-BootCamp cartfx/quartus/RBF_SHA256.txt; in main since v1.11): v2.3, 14 Nov 2026 -
    //the PSRAM read in 5 clocks ('cartfx-<game>') and in 8 ('cartfx-<game>8'); v2.2 and v2.1, 13 Nov 2026 (in 5, no counter 9)
    //v4 and v3 (15 / 14 Nov 2026): Hurrican's only, read in 5; v4 passes CFXTEST 4 on the console. The model is v2.3's
    //(the same commands): their diagnostic counters 10-14 read 0 here.
    {"8846413096d9f4d7bf2d3fa95232a888b75a3b04055da33cd00ace526715196e", "cartfx v4 T5 for Hurrican CD32X", "cartfx-hur"},
    {"ecbf90f7dc911a0b838049351e1a2bb20f7db8c489c4b6638790bdf981bf7bda", "cartfx v3 T5 for Hurrican CD32X", "cartfx-hur"},
    {"fb671ec9529ad465a86999abc991af6e5cfa970f71287bca75b0a3b53e6cd4ac", "cartfx v2.3 T5 for Hurrican CD32X", "cartfx-hur"},
    {"620b265be6cea9f94705ac87f5e0f2f83e04711309410f3d53948e339f15f4ac", "cartfx v2.3 T5 for Jazz CD32X REV", "cartfx-oj"},
    {"b3f596cb87f02f349fbc743ab8badb9e4bcdc869b05785e28aea2f35b472a289", "cartfx v2.3 T5 for SuperTux CD32X REV", "cartfx-stx"},
    {"92e1fb731684c70129340b637cfd5c374e7002af6629e0ee6d832e04aa6e9020", "cartfx v2.3 T8 for Hurrican CD32X", "cartfx-hur8"},
    {"7c171d02689b1bec3f9413bbda65ec0fdbd4fd69b9027b4b255b4e0fab51418a", "cartfx v2.3 T8 for Jazz CD32X REV", "cartfx-oj8"},
    {"ecb80a9297a7934346a571022415b947164d96a177e5c7914b778860ca8f57a1", "cartfx v2.3 T8 for SuperTux CD32X REV", "cartfx-stx8"},
    {"147a841ae9e29571643f9dd8055c662fefa22069332d92b922ef6aac179ed3a6", "cartfx v2.2 for Hurrican CD32X", "cartfx-hur-v22"},
    {"764d9bb646d43c7e9d223379b51e16caef579b35e6d8dc3d91dc261ca4477666", "cartfx v2.2 for Jazz CD32X REV", "cartfx-oj-v22"},
    {"3220a5d76c4fccede5b5fd817d7d7e778ce8b20b3ba40461a63bc306aae37554", "cartfx v2.2 for SuperTux CD32X REV", "cartfx-stx-v22"},
    {"21a53854c48359c8cc506c1e7eb8036ebb3f5dd00f4138fccfb965d5896927a9", "cartfx v2.1 for Hurrican CD32X", "cartfx-hur-v22"},
    {"74d8b8b5e840222111b1ca96d95186912da063e1d0fa19f313ba8b66b884ac4e", "cartfx v2.1 for Jazz CD32X REV", "cartfx-oj-v22"},
    {"768bcc63ed39b01e62f72ba4c3819b3a06f5938c350a14c3bad1c82d96156c1a", "cartfx v2.1 for SuperTux CD32X REV", "cartfx-stx-v22"},
    //Sapphire CD32X (MicroNut99/Sapphire_CD32X, Gate of Thunder's cart core + the Arcade Card): fit 4 (md5 8ac45e06...),
    //the core of the console kits v38-v43 (29 Nov 2026); the model is its step 2 (SAPX_STEP=1 the older step)
    {"2a89ca09ff457e16e710824d2e54608d4f784df77cc7800567cd2f713111d889", "Sapphire CD32X's cart core, fit 4", "sapx"},
    //OutRun CD32X (MicroNut99/cannonballcd32x fpga/orfx), built by the owner with Quartus: kit 13 (13 Nov 2026), kit 14 (22 Nov)
    {"16b06e0ec7cb77d7543f09cca1b7fe3945ab8ccec76a882f95a8a66df68be199", "OutRun CD32X's renderer, kit 13", "orfx"},
    {"e2a3494875fe1c34a8486be0937490359874d7a9de461d89b7fc2864a53c884c", "OutRun CD32X's renderer, kit 14 (the picture read ahead)", "orfx"},
    {"2edcd1a6106069c054677e13a6fe09b7634d2f7691c1fab287646f44fc910065", "OutRun CD32X's renderer, kit 16 (the FM effects)", "orfx16"},   //(29 Dec 2026)
    {"760b6699aca0bf108d261ecef5738e02ec3c70851b0190347eca6a5c7962e77e", "OutRun CD32X's renderer, kit 15 (the FM effects)", "orfx15"},   //(29 Dec 2026)
    {"b9f96f1fc02b761bdadbd1c05491165232ab1f3121c7abfbe41f35e680488e4b", "Gate of Thunder CD32X's cart core, step 21 (md5 dd3dc335...)", "gotx"},
    //Tomba CD32X's engine (MicroNut99/Tomba_CD32X fpga/, docs/02): build 10, 21 Nov 2026 - TBTEST's frames right on the
    //console under the slave SH2's reads (rbf md5 d083a27c)
    {"934271eb27c3381af811ce44d9d966378cbc7b68834ef96aef33afcc20eb5840", "Tomba CD32X engine build 10", "tomba"},
    //build 11 (Tomba_CD32X docs/09, 21 Nov 2026): + window 3's bank set by the SH2 (rbf md5 c6f76215)
    {"60334c6b547eb9190d395ae0a43b29f0e707219e4b307a0962f32e76c565e0be", "Tomba CD32X engine build 11", "tomba11"},
    //Mega Man X CD32X fit 5 (MegaManX_CD32X docs/05, 22 Nov 2026): the SNES engine (rbf md5 80e93119)
    {"46fe93d6688ca0a5831820544a0c8a0eeceaa859dccee71be19f65e9650f579f", "Mega Man X CD32X fit 5", "mmx5"},
    //fit 6 (MegaManX_CD32X docs/06, 22 Nov 2026): + the menu's hold, reset and pokes (rbf md5 494edf81)
    {"c9f8ee35f1ba6694843e10aafef1b38623980e2e4440e543163827cee206fbf8", "Mega Man X CD32X fit 6", "mmx"},
    //fit 7 (MegaManX_CD32X docs/07, 22 Nov 2026): 8-bit pictures with their palette (rbf md5 197707cb)
    {"e19146bec16c70ce69a69a38ec371f309e6f8638c94e4f19761a11ccbdd849ed", "Mega Man X CD32X fit 7", "mmx7"},
    //fit 8 (MegaManX_CD32X docs/08, 22 Nov 2026): + the song word (rbf md5 b165b205)
    {"13f1103661d46b2329393db2799290ea2703a9abea767f7960b10ae33a10e063", "Mega Man X CD32X fit 8", "mmx8"},
    //fit 9 (MegaManX_CD32X docs/11, 23 Nov 2026): + each picture as runs for the 32X VDP's mode 3 (rbf md5 875d31d1)
    {"bb5db4e23b22e6bafc4d27c6cf2e04e00587dc0453b892c5e0bfb1317e08cd4c", "Mega Man X CD32X fit 9", "mmx9"},
    //R-Type Leo 32X MD+FX / Gunforce2 32X MD+FX: their M92 cores as the owner's kits carry them (5 Dec 2026) - model 'm92'
    //(with m92host: the game itself, m92fx_board.h LIVE; without it the replay)
    {"6fd51999ec05def63b50da93cd91a9264360e605ab403bf724f8a3869bba4bef", "Gun Force II sd_v01's M92 core", "m92"},
    {"aefbbf378c04d9d6b99c3a6bf0b15fffd51dfbd2da951ba1891980b7ea6b6233", "Gun Force II sd_v02's M92 core", "m92"},
    {"7c1653cb5aca539abba7a662f2e207bd10321048745eb71aabb363dc6a336982", "Gun Force II sd_v03's M92 core", "m92"},
    {"a5c58f1032e552075bd96d0e0ecda9f0862c19f9c21211060d98e4d3fada24e2", "Gun Force II sd_v06's M92 core", "m92"},
    {"7db589495d3c1e02fa3fcc11f9970fdfb10b3433783c1750402a988efbb9b8d1", "Gun Force II fit 16's M92 core", "m92"},
    {"57e8f3e5f80218c4f8a7028677e11eb75336f8a47c568873abb6465e8822e42d", "Gun Force II core 0x0215's M92 core", "m92"},
    {"1fa0477c3e8695b8637e9cb355f8a0aded92f658587ef3db4c853e4eba019ce1", "Gun Force II core 0x0217's M92 core", "m92"},
    {"28557dc3c3baea3683bb21c3c7dca75940ae98152438d8c8fa87c4ae4a5160ec", "Gun Force II fit 18Lg's M92 core", "m92"},
    {"eedcb651b18e76b52e248346337955e1d707165481a257ed03dd808bf8fb5f20", "Gun Force II fit 19g's M92 core", "m92"},
    {"6df165425f7f6183a1c481c1b6e47551d3828e5c0850ab468d280f9ee1db95bd", "Gun Force II fit 20g (read)'s M92 core", "m92"},
    {"6ad2b67dd2a82d534acab0833806efa215a7803b95875b6e062cffde0e746189", "Gun Force II fit 20g (write)'s M92 core", "m92"},
    {"f12382f6ce369936530a6ff2532060f9b7d3f3992221265e06e27d9bd579dc46", "Gun Force II fit 21g's M92 core", "m92"},
    {"60cb49a02e501fc861d1f7a1e75f8d2952823f382ed381d2843f69a703b5c138", "Gun Force II fit 22g seed 3's M92 core", "m92"},
    {"379404bd0100521bf02bd4fc55fde11c5f190925967c01f7bf53de2778cf152a", "Gun Force II fit 21g seed 5's M92 core", "m92"},
    {"700bd68bbd058dfbc000db45c020960cc767e0f55ef9334ff0089931175918a1", "Gun Force II core 0x0218 seed 2's M92 core", "m92"},
    {"b346fc493643b5cd0b222d0dbb1f08b56be6e49b73cc46594a6e265dda87510c", "Gun Force II core 0x0219 seed 2's M92 core", "m92"},
    {"68d4d3ecc690332388cc581e987bed8567337b08bc12a6ff19ac02d472d59ca5", "R-Type Leo core 0x0201's M92 core", "m92"},
    {"df7d93fea4067941b2e00aa7676e3f5b74d26bc5b1daa10320736911836d371b", "R-Type Leo fit 18r's M92 core", "m92"},
    {"879aa5fe8b0d7ff506d6f0be7083fbf752bbbfb04c07aef60b89cee5fdc19af0", "R-Type Leo fit 19r's M92 core", "m92"},
    {"2e133e8089ce98b719da1a89357deb93d5361ea7b9d3e0652724ffd5ac8b6345", "R-Type Leo core 0x0203's M92 core", "m92"},
    {"d2232b997b1541cd1f27dcc2ef7cc90388b575a78e4d3518c1ea6a6d91382a96", "R-Type Leo core 0x0204's M92 core", "m92"},
    {"266bb90a3a9853b222c49db519376d772d010fc79039f1a0b8330959c0f311c6", "R-Type Leo core 0x0205's M92 core", "m92"},
    {"6b40536f1fcb8e1837792d822932e71f3e0e3d6d31837d18db85682ac4569c4d", "R-Type Leo core 0x0206's M92 core", "m92"},
    {"c884cffd41dc61475a93585f51ce07fd33179e94b71989557ddb76c35bd9e85f", "R-Type Leo core 0x0207's M92 core", "m92"},
    {"7646fc4a1acb4760e1cc8ad72feb17f7add82d4228c41719aeeeb599a6e0803d", "R-Type Leo core 0x0208's M92 core", "m92"},
    {"5c555d4d8d476867583cf72b9bc73684c74438ee741518cc19feb84c362f2ab0", "R-Type Leo core 0x0209's M92 core", "m92"},
    {"61592cad688d8d1b5cbe7a3a7c94228c5c666c4247c84919f56db94df760ca2a", "Super Turrican 2 32X MD+FX st2fit2 (fit 11)", "st2"},
    {"31b39ee4fc3cbc3389fc8777d36164f1bd4a80dd8f81eedd4599c264f0121886", "Super Turrican 2 32X MD+FX st2fit3 seed 2 (fit 12)", "st3"},
    //Road Rash CD32X (MicroNut99/RoadRash32X_CD32X fpga/rrfx), built by the owner with Quartus: 23 Nov 2026 (v199-v203), 28 Nov (v204 on: register 25 bit 7, the lines' checks)
    {"e953ff5d71497e6fbe4dac57c74f11e26ad1f3247a7adbbc2bc33eb493b199ec", "Road Rash CD32X's renderer, 23 Nov 2026", "rrfx"},
    {"fa192e40e313afdef331287b9364695c0d23d06ae8b5627606992b4ec90c90b3", "Road Rash CD32X's renderer, 28 Nov 2026 (the lines' checks)", "rrfx"},
    //build 12 (Tomba_CD32X docs/15-16, 23 Nov 2026): the PS1's CPU in the engine (tmips), the model unit gone (rbf md5 6aedb692;
    //its op 8 latches the GTE register addressed before - 'tomba12' models that, 'tomba12b' the source's C_GR1)
    {"d53a4968ae24ee5cee7b7f3d42cf22f53aedfcc3702a5ab3f732fabe37323e3b", "Tomba CD32X engine build 12", "tomba12"},
    //MicroNut99/JumpingFlash_CD32X fpga/jfgeo (map_ssf + the cart geometry engine) at 4afaa87, Quartus 25.1std
    //Lite on the owner's PC, 7 Nov 2026 (a rebuild of other sources needs its "jfgeo" sidecar)
    {"aeaddfec1c2dfa70d7ea523450d6f796c0142cecabb441a895a6d10d83ba31d0", "Jumping Flash CD32X core (SSF + geometry engine)", "jfgeo"},
  };
  static constexpr const char* rbfModels[] = {"ssf", "dracx", "gotx", "ordbg", "orfx", "orfx15", "orfx16", "cartfx-hur", "cartfx-oj", "cartfx-stx",
                                               "cartfx-hur8", "cartfx-oj8", "cartfx-stx8",
                                               "cartfx-hur-v22", "cartfx-oj-v22", "cartfx-stx-v22", "shfx", "m92", "tomba", "tomba11", "mmx", "mmx5", "mmx7", "mmx8", "mmx9", "st2", "st3", "st4", "sapx", "dvfx", "dvfx2", "dvfx3", "dvfx4", "dvfx5", "doomsfx", "neo68k", "rrfx", "tomba12", "tomba12b", "jfgeo"};    //the models this board has (more as cores are added)

  auto identifyRbf() -> void {
    rbfModel = "";
    auto fp = pak->read("mega-pro.rbf");
    if(!fp) return;
    if(x7) { print("[EverDrive X7] mega-pro.rbf ignored: the X7 loads no FPGA configuration from its card\n"); return; }
    if(auto e = getenv("ARES_RBF"); e && string{e} == "0") { print("[EverDrive PRO] mega-pro.rbf ignored (ARES_RBF=0)\n"); return; }
    std::vector<u8> data(fp->size());
    fp->read({data.data(), data.size()});
    string digest = Hash::SHA256(data).digest();
    string name, model;
    for(auto& k : rbfKnown) if(digest == k.sha256) { name = k.name; model = k.model; }
    if(auto side = pak->read("mega-pro.rbf.ares")) {     //a configuration of our own: its model by name
      string line;
      for(u32 n : range(side->size())) { char c = side->read(); if(c == '\n' || c == '\r') break; line.append(c); }
      line.strip();
      if(line) {
        auto parts = nall::split(line, " ");
        model = parts.size() ? parts[0] : line;
        rbfParams = line;
        if(!name) name = {"our own configuration (", line, ")"};
      }
    }
    bool known = false;
    for(auto m : rbfModels) if(model == m) known = true;
    if(!name) name = "an unknown configuration";
    if(known) {
      rbfModel = model;
      print("[EverDrive PRO] mega-pro.rbf: ", name, " (sha256 ", digest.slice(0, 16), "...): modelled as '", model, "'\n");
    } else {
      rbfModel = "ssf";
      print("[EverDrive PRO] mega-pro.rbf: ", name, " (sha256 ", digest.slice(0, 16), "...)", model ? string{" - model '", model, "'"} : string{},
            ": NOT modelled - ares runs the built-in SSF mapper; the console would run that file\n");
    }
  }

  //DraculaX CD32X (MicroNut99/DraculaX_32X docs/100, docs/101): the 'dracx' configuration - map_ssf with the PC Engine
  //CD engine beside it. Its contract with the 68000 and the SH2 is two banks: window 7's (the sector feed, the register
  //window, the CD unit's load port, the start, the pad) and window 6's (the video window). The engine is the machine
  //its FPGA was proven against (board/dracx: the cart's C models, equal to Mednafen from power-on): the cart's thread
  //runs it at the PC Engine's master clock, and an access to those banks brings it to the accessing CPU's time first.
  //Not modelled: the engine's holds of the master clock for its own memories (no time in the game's), the save state.
  //Road Rash CD32X's renderer core (MicroNut99/RoadRash32X_CD32X fpga/rrfx; rrfx/rrfx_board.h): map_ssf with a renderer
  //that answers cart 0x380000-0x3DFFFF once its key is read and reads the game's data from both PSRAMs.
  bool rrfx = false;                        //rbfModel == "rrfx"
  RrFx rfx;
  u32 rrV = 0; u64 rrLines = 0;             //the model's time: the VDP's lines counted (63.6 us each, NTSC)
  auto rrNowUs() -> u64 {
    u32 v = vdp.vcounter();
    u32 d = v >= rrV ? v - rrV : v + vdp.frameHeight() - rrV;   //(until 13 Nov a gap over 100 lines counted as one: the core looked slow after every wait for the refresh)
    rrLines += d; rrV = v;
    return rrLines * 63556 / 1000;
  }
  bool dracx = false;                       //rbfModel == "dracx"
  //OutRun CD32X's debug core (fpga/ordbg, ordbg_model.h): map_ssf and a recorder answering cart 0x3E0000-0x3EFFFF
  bool ordbg = false;                       //rbfModel == "ordbg"
  OrDbg od;
  //OutRun CD32X's renderer core (fpga/orfx, orfx/orfx_board.h): the debug core above plus the renderer answering cart
  //0x380000-0x3DFFFF once its key is read
  bool orfx = false;                        //rbfModel == "orfx"
  //DOOM CD32X's sound-effects core (MicroNut99/D32XR_CD32X fpga/doomsfx, branch sdcard): krikzz's map_ssf and, beside it,
  //six voices from the second PSRAM. Console reads of cart 0x3FFC00 + 2b send the byte b, of 0x3FFE00 + 2k read status
  //word k; the sound: the model (doomsfx/doomsfx.c, equal to the core sample for sample in Verilator), 44,100 Hz.
  bool dmOn = false;                        //rbfModel == "doomsfx"
  sfx_t* dm = nullptr;
  std::vector<uint16_t> dmRing;             //(kit 5) the SRAM chip's words: the music's stream
  std::vector<uint16_t> dmBank;             //the second PSRAM's words (cart 0x800000 on), as the MCU's copies leave them
  Node::Audio::Stream dmStream;
  f64 dmOwed = 0;
  //(the MCU's copy into the PSRAM: edioBulk below, with DevilutionCD32X FX's - it fills both sound cores' banks)
  OrFx fx;
  //Super Hang-On CD32X FX (shfx/shfx_board.h): the arcade's main CPU and video on the cart, the sub's world at cart
  //0x160000-0x19FFFF, registers at 0x07F000, pictures at 0x300000; its ROMs packed from bank 16
  bool shfx = false;                        //rbfModel == "shfx"
  ShFx sh;
  //R-Type Leo MD-FX / Gun Force II CD-FX (m92fx/m92fx_board.h): the M92 core's window in bank 26, its pictures and sound
  //commands replayed from a recording of the core's RTL (M92_REPLAY); traps for cart ROM reads once it runs
  bool m92fx = false;                       //rbfModel == "m92"
  M92Fx mf;
  //(its time: the frames since power-on and the line in this one - nowUs() loses the time between two accesses more
  //than 100 lines apart, and the 32X program leaves the cart alone while it waits for a blank)
  u64 mfFrames = 0;
  auto mfNow() -> u64 {
    u32 v = vdp.vcounter(); u32 l = v <= 0xea ? v : (v >= 0x1e5 ? v - 0x1e5 + 0xeb : 0xea);
    u64 t = mfFrames * 1'000'000 / 59.923 + ((l + 262 - 224) % 262) * 63556 / 1000;
    if(t < mfLast) t = mfLast;   //(between line 224 and the blank's edge: the frame not counted yet - never backwards)
    return mfLast = t;
  }
  u64 mfLast = 0;

  //A fault the console has and the emulator cannot have by itself: a USB read of the cart's memory (edlink memrd) while
  //the game runs. In krikzz's base (lib_base pi_map.sv, dma.sv, mem_ctrl) the MCU's address and OE then replace the
  //console's on that PSRAM chip: a console read of it gets the word at the MCU's address, nothing waits, nothing is
  //told (MicroNut99/DraculaX_32X docs/177-178: every freeze of its v14-v25 came with such a read). To exercise it:
  //  ARES_EDP_USB="period=3000,len=2048,at=0x1ff800,chip=0"  every `period` ms a read of `len` bytes from MCU address
  //  `at` (chip 0 = banks 0-15, chip 1 = banks 16-31), about 1 byte a microsecond; each console read of that chip
  //  meanwhile gets the MCU's word. "[edp usb]" lines (the first 20) and a count at the end. The real core counts such
  //  accesses for the MCU (fpga/orfx registers 80-95, word 15) - the rule is: never read the cart's memory in a run.
  struct EdpUsb {
    u32 period = 0, len = 0x800, at = 0x1ff800, chip = 0, hits = 0;
    EdpUsb() {
      auto e = getenv("ARES_EDP_USB"); if(!e) return;
      for(const char* p = e; p && *p; p = strchr(p, ','), p = p ? p + 1 : nullptr) {
        const char* q = strchr(p, '='); if(!q) break;
        u32 v = (u32)strtoul(q + 1, nullptr, 0);
        if(!strncmp(p, "period", 6)) period = v; else if(!strncmp(p, "len", 3)) len = v;
        else if(!strncmp(p, "at", 2)) at = v; else if(!strncmp(p, "chip", 4)) chip = v & 1;
      }
      fprintf(stderr, "[edp usb] a USB read of chip %u, %u bytes from 0x%07x, every %u ms\n", chip, len, at, period);
      atexit([] { fprintf(stderr, "[edp usb] console reads that got the MCU's word: %u\n", self().hits); });
    }
    static auto self() -> EdpUsb& { static EdpUsb u; return u; }
    //the MCU's word for a console read of this word (true), or not now
    template<typename Rd> auto take(u32 word, u64 us, u32 words, Rd ram, u16& v) -> bool {
      if(!period || (word >> 22 & 1) != chip) return false;      //(word: 23-bit word index; bit 22 = 8 MB = chip 1)
      u64 ph = us % ((u64)period * 1000);
      if(ph >= len) return false;
      u32 mw = ((at + (u32)ph) >> 1) % words;
      v = ram(mw);
      if(++hits <= 20) fprintf(stderr, "[edp usb] t=%.3f s: a console read of word 0x%06x got the MCU's (0x%06x)\n", us / 1e6, word, mw);
      return true;
    }
  };
  EdpUsb& usb = EdpUsb::self();
  u32 odV = 0; u64 odLines = 0;           //the model's time: the VDP's lines counted (63.6 us each, NTSC; the
  auto nowUs() -> u64 {                   //threads' clocks are not absolute: the scheduler subtracts from them)
    u32 v = vdp.vcounter();
    u32 d = (v - odV) & 511; if(d > 100) d = 1;    //(the counter jumps from its bottom line to its top: one line)
    odLines += d; odV = v;
    return odLines * 63556 / 1000;
  }
  struct Dx {
    bool on = false;                        //started (the read of + 0x40080)
    bool armed = false;                     //the load port's word 0xFF was 'DXON' (DraculaX docs/102): the start read may start
    u16 cfgHi = 0; u32 cfg[256] = {};       //the load port: FwState's words (cd_fw.h), 0xC0 / 0xC1 the two steps
    u32 lblHi = 0, lbl = 0;                 //the sector label, its high part, then the whole
    bool full = false; u32 have = 0;        //the spare holds sector `have`
    u32 c1n = 0;                            //(DraculaX docs/197: sectors fetched from chip 1)
    u8 sec[2048] = {};
    u8 bram[2048] = {}; bool bramSet = false;   //(DraculaX docs/118) the backup RAM's port: written before the start
    u8 pad = 0;                             //the pad (Mednafen's order), before and after the start
    u32 tab[3 + 6 * 101] = {};              //the disc's table for the machine, from the load port
    std::vector<u8> rom;                    //the System Card, from bank 16 at the start
  } dx;
  static constexpr u32 MasterClock = 21'477'270;   //the PC Engine's (NTSC 6 x 3.579545 MHz)

  //Gate of Thunder CD32X (MicroNut99/Gate-of-Thunder_CD32X docs/36, docs/37): the 'gotx' configuration - map_ssf (krikzz's,
  //unchanged) with GoT's PC Engine CD engine beside it. Its whole contract is bank 26 (docs/36 §2, docs/38: page 6's window 6):
  //+0x00000-0x213FF the video window (VRAM, stamps, colours, sprite table, snapshot, line table), +0x40000 the register window
  //(+0x40080 the start), +0x41000 the CD unit's load port (word 0xFF the key 'GTON'), +0x48000 the pad. No sector feed: the
  //data track is in PSRAM chip 1 from bank 16 (track 2, LBA 3590 on, 2 KB a sector, 64 KB skipped at sector 992: docs/38),
  //the System Card at bank 27. The machine is gotm.c (board/gotx: Dracula X's dxm.c with GoT's timer, equal to Mednafen from
  //power-on, docs/35), in namespace gotx. Not modelled, as dracx: the engine's own master-clock holds, the save state.
  bool gotx = false;                        //rbfModel == "gotx"
  inline static u64 gxPadReads = 0;
  struct Gx {
    bool on = false, armed = false;         //started (the read of + 0x40080); the key taken
    u16 cfgHi = 0; u32 cfg[256] = {};       //the load port: FwState's words (cd_fw.h)
    u8 pad = 0;
    u32 tab[3 + 6 * 101] = {};
    std::vector<u8> rom;                    //the System Card, from bank 27 at the start
    bool autorun = false, asked = false, live = false, fell = false; s32 want0 = 0;   //(GoT docs/41, 45: the key 'GTAR', the traps)
    bool again = false, pkBr = false; u16 pkHi = 0, pkA = 0;   //(GoT docs/58, step 20: the key 'GTRS' taken - the next start is a restart; the poke port's address. docs/63, step 21: pkBr - the poke port and the window's first 2 KB are the backup RAM)
  } gx;
  //Error traps of the PC Engine CD cart cores (Dracula X CD32X docs/175-178, Gate of Thunder CD32X docs/45 and its
  //CONSOLE_FINDINGS.md; README-CD32X "Error traps"): what the console's cart does differently from a plain emulation,
  //modelled as the core does it and printed - "[<core> TRAP] ..." the first time, then at the 2nd, 4th, 8th ... time - so an
  //ares run shows the console's failure modes.  The PC Engine CD cores share them (both give PSRAM chip 1 to the engine
  //once it runs); a new core gets a row in TrapCore and uses the same kinds.
  //  kind 0/1: the console reads / writes PSRAM chip 1 (banks 16-30) after the start, outside the core's own windows
  //  kind 2: the PC Engine CPU runs in the I/O page (below $2000) after having run above it (gotx: the last 64 PCs)
  //  kind 3: SELECT asked by the SH2 (the cores never give it: RUN + SELECT is the PC Engine's soft reset)
  //  kind 4: the backup RAM differs from the cart's (the cart's sram is uninitialised)
  enum TrapCore : u32 { TrapDracx, TrapGotx, TrapCartfx, TrapTomba, TrapSapphire, TrapSapx, TrapCores };
  inline static u64 trapN[TrapCores][8] = {};
  static auto coreTrap(u32 core, u32 kind, const string& what) -> void {
    static const char* names[TrapCores] = {"dracx", "gotx", "cartfx", "tomba", "sapphire", "sapx"};
    u64 n = ++trapN[core][kind & 7];
    if(n == 1) print("[", names[core], " TRAP] ", what, "\n");
    else if((n & (n - 1)) == 0) print("[", names[core], " TRAP] (x", n, ") ", what, "\n");
  }
  auto gxTrap(u32 kind, const string& what) -> void { coreTrap(TrapGotx, kind, what); }
  //(Sapphire CD32X docs/60) its stand-in for the cart's PC Engine (sapphire-huchost.hpp: no core yet) takes the same
  //kinds, so a run shows what the core-to-be will not serve: chip 1 after the start (the System Card and track 2 are
  //the engine's there, as in both cores), SELECT, the CPU below $2000 at a frame's end
  auto spTrap(u32 kind, const string& what) -> void { coreTrap(TrapSapphire, kind, what); }
  auto dxTrap(u32 kind, const string& what) -> void { coreTrap(TrapDracx, kind, what); }
  static constexpr u32 GxBank = 26, GxDataBank = 16, GxScBank = 27, GxLba0 = 3590, GxSectors = 1882, GxPageSectors = 992;

  //Sapphire CD32X (MicroNut99/Sapphire_CD32X docs/62-66): the 'sapx' configuration - Gate of Thunder's console-proven cart
  //core (its step 20: krikzz's map_ssf unchanged, the whole contract in bank 26, the System Card at bank 27) with what
  //Sapphire's game needs more (fpga/gotcore/make_core.py, core ID 0x5A01, step A1 in the busy word's high byte):
  //  - the Arcade Card (sap_ac.sv, the lean one): its 2 MB in PSRAM chip 1 from bank 16 (an even byte the word's high
  //    half), taken from there at the start (the card at power-on is what the cart's PSRAM holds: Mednafen's is zero);
  //    the busy word's bit 2 when the game uses what the lean card leaves out;
  //  - the sector port in place of GoT's PSRAM feed: the SH2 gives the CD unit each sector - a read of + 0x47000 starts
  //    one at the LBA wanted now (+ 0x40000 / + 0x40002 bits 4-0), reads of + 0x46000 + (byte << 1) its 2,048 bytes in
  //    order, + 0x47800 ends it; the busy word's (+ 0x40004) bit 1 says a sector is wanted. While the CD unit waits for
  //    one, the engine's master clock stands still (the machine's sapm_waiting), as on the cart;
  //  - the poke port (GoT's step 20) and Sapphire's CD RAM side of it: + 0x43000 + (h << 1), h bit 3 CD RAM, bits 2-0 its
  //    8 KB bank; + 0x42000 + (a << 1) the peek (base RAM's byte at + 0x40002's high byte; CD RAM's at + 0x40010: the
  //    byte, then bit 7 "valid");
  //  - GoT's sound log (+ 0x4E000), the key 'GTRS' (the engine's reset alone), SELECT given (step 19 on); no auto-RUN.
  //The machine is tools/m2host/sapm.c (board/sapx: Dracula X's dxm.c with the card, equal to Mednafen from power-on,
  //Sapphire docs/53), in namespace sapx. Not modelled, as dracx and gotx: the engine's own master-clock holds, the save state.
  bool sapx = false;                        //rbfModel == "sapx"
  struct Sx {
    bool on = false, armed = false, again = false;   //started; the key taken; 'GTRS' taken (the next start is a restart)
    u16 cfgHi = 0; u32 cfg[256] = {};       //the load port: FwState's words (cd_fw.h)
    u8 pad = 0;
    u32 tab[3 + 6 * 101] = {};
    std::vector<u8> rom;                    //the System Card, from bank 27 at the start
    bool live = false, fell = false;        //(the PC Engine CPU above $2000 once; the trap given)
    u16 pkAh = 0, pkA = 0; u8 pkHi = 0;     //the poke port: the address's bits 12-2, the address; h
    u8 prQ = 0; bool prV = false;           //the CD RAM peek's byte, and that it is there
    bool full = false; u32 have = 0, spLba = 0, spN = 0; u8 sec[2048] = {};   //the sector port: the CD unit's next sector
    u64 sectors = 0, waits = 0; u32 flags = 0;
  } sx;
  static constexpr u32 SxBank = 26, SxScBank = 27, SxCardBank = 16;
  auto sxTrap(u32 kind, const string& what) -> void { coreTrap(TrapSapx, kind, what); }

  auto frequency() -> u32 override { return neo ? 12'000'000 : shfx ? 6'293'700 : dracx || gotx || sapx || mxOn ? MasterClock : Interface::frequency(); }

  //the cart's thread: the machine to its own time, a few hundred master clocks at a time; while it waits for a
  //sector (dxm_waiting), its time stands still and only the thread's goes on
  auto main() -> void override {
    if(neo) return neo->main();   //(neo68k: the Neo Geo's 68000 on the cart, Metal Slug CD32X)
    if(sapx) {
      if(!sx.on) return step(256);
      if(getenv("SAPX_TRACE")) { static u64 n; if(++n % 83'000 == 0) print("[sapx] machine frame ", sapx::sapm_frame(), " time ", (s64)sapx::sapm_now(), " drive next ", sapx::sapm_drive_next(), " waits ", sx.waits, " sectors ", sx.sectors, " missed ", sapx::sapm_missed(), " pad ", hex(sx.pad, 2L), "\n"); }
      s64 t0 = sapx::sapm_now(), t = sapx::sapm_run_until(t0 + 256);
      {   //(GoT docs/45: the CPU in the I/O page - the cart's ring stands there; not the reset's own first PCs)
        unsigned nx; const u16* pcs = sapx::sapm_pcs(&nx); u16 pc = pcs[(nx + 511) & 511];
        if(pc >= 0x2000) sx.live = true;
        else if(sx.live && !sx.fell) {
          sx.fell = true; string l = {"the PC Engine CPU runs at PC ", hex(pc, 4L), " (the I/O page) at machine frame ", sapx::sapm_frame(), "; the last 64 PCs:"};
          for(u32 i : range(64)) l.append(" ", hex(pcs[(nx + 448 + i) & 511], 4L));
          sxTrap(2, l);
        }
      }
      if(sapx::sapm_waiting()) { sx.waits++; return step(256); }   //(the CD unit waits for its sector: the engine's time stands still)
      return step(t <= t0 ? 256 : (u32)(t - t0));
    }
    if(shfx) {   //a line of the arcade's frame (400 pixels at 6.2937 MHz)
      if(!sh.on) {
        std::vector<u8> pack(0x200000);
        for(u32 n : range(0x100000)) { n16 w = ram[(16u << 18) + n]; pack[2 * n] = w >> 8; pack[2 * n + 1] = (u8)w; }
        sh.start(pack);
      }
      sh.step();
      return step(400);
    }
    if(mxOn) {
      if(!mx.on || mx.hold) return step(256);   //(held: no ticks, its time does not pile up)
      if(mxSlice == 0) mxRunFrame();
      {   //(the frame's sound-port writes enter the log over the frame, 1/16 a slice - as the 65816 makes them - not at
          // once: a frame of a bank's upload is ~840 writes, more than the core's 512; the 32X has to keep up as on the console)
        u32 n = (u32)((mxQ.size() * (mxSlice + 1)) / 16) - mxQd;
        for(u32 k : range(n)) { mxLog[mxLogWp] = mxQ[mxQd + k]; mxLogWp = (mxLogWp + 1) & 511; }
        mxQd += n;
      }
      mxSlice = (mxSlice + 1) & 15;
      return step(MxFrame / 16);
    }
    if(gotx) {
      if(!gx.on) return step(256);
      if(getenv("GOTX_TRACE")) { static u64 n; if(++n % 83'000 == 0) print("[gotx] machine frame ", gotm_frame(), " time ", (s64)gotm_now(), " drive next ", gotm_drive_next(), " missed ", gotm_missed(), " pad reads ", gxPadReads, " pad ", hex(gx.pad, 2L), "\n"); }
      s64 t0 = gotm_now(), t = gotm_run_until(t0 + 256);
      {   //(docs/45: the CPU in the I/O page - the cart's ring stands there; not the reset's own first PCs)
        unsigned nx; const u16* pcs = gotm_pcs(&nx); u16 pc = pcs[(nx + 511) & 511];
        if(pc >= 0x2000) gx.live = true;
        else if(gx.live && !gx.fell) {
          gx.fell = true; string l = {"the PC Engine CPU runs at PC ", hex(pc, 4L), " (the I/O page) at machine frame ", gotm_frame(), "; the last 64 PCs:"};
          for(u32 i : range(64)) l.append(" ", hex(pcs[(nx + 448 + i) & 511], 4L));
          gxTrap(2, l);
        }
      }
      return step(t <= t0 ? 256 : (u32)(t - t0));
    }
    if(!dracx) return Interface::main();
    if(!dx.on) return step(256);
    if(getenv("DRACX_TRACE")) {   //(a line about every second of the cart's thread: the machine's state)
      static u64 n; if(++n % 83'000 == 0) print("[dracx] machine frame ", dxm_frame(), " time ", (s64)dxm_now(), " waiting ", dxm_waiting(),
        " drive next ", dxm_drive_next(), " spare ", dx.full ? (s32)dx.have : -1, " missed ", dxm_missed(),
        " psg ctl ", hex(dxm_psg()[4], 2L), " ", hex(dxm_psg()[12], 2L), " ", hex(dxm_psg()[20], 2L), " ", hex(dxm_psg()[28], 2L), " ", hex(dxm_psg()[36], 2L), " ", hex(dxm_psg()[44], 2L),
        " f0 ", hex(dxm_psg()[3] << 8 | dxm_psg()[2], 3L), " bal ", hex(dxm_psg()[49], 2L), " nz ", hex(dxm_psg()[39], 2L), " ", hex(dxm_psg()[47], 2L), " dda ", (u64)dxm_psg_dda(), "\n");   //(DraculaX docs/185)
    }
    s64 t0 = dxm_now(), t = dxm_run_until(t0 + 256);
    step(dxm_waiting() || t <= t0 ? 256 : (u32)(t - t0));
  }

  //DRACX_MASKS=<file> (DraculaX docs/104): the pad from a recording instead of the SH2's - a u16 libretro mask a frame
  //from the machine's power-on, each taken at the frame's end as tools/m2host/dxm_pc.c does, so the run is the
  //recording's (Mednafen's, frame for frame). DRACX_HASHES=<file>: each frame's dxm_hash, to set against dxm_pc's.
  inline static std::vector<u16> dxMasks;
  inline static FILE* dxHashes = nullptr;
  static auto dxFrame(void*, long k) -> void {
    if(dxHashes) { fprintf(dxHashes, "frame %ld hash %08x\n", k, dxm_hash(0)); fflush(dxHashes); }
    if(!dxMasks.empty()) dxm_pad(k + 1 < (long)dxMasks.size() ? dxMasks[k + 1] : 0);
  }
  auto dxReplay() -> void {
    dxMasks.clear();
    if(auto p = getenv("DRACX_MASKS")) if(FILE* f = fopen(p, "rb")) {
      u16 m; while(fread(&m, 2, 1, f) == 1) dxMasks.push_back(m); fclose(f);
      print("[EverDrive PRO] dracx: the pad from ", p, " (", dxMasks.size(), " frames)\n");
    }
    if(auto p = getenv("DRACX_HASHES")) dxHashes = fopen(p, "w");
    if(!dxMasks.empty() || dxHashes) dxm_on_frame(dxFrame, nullptr);
  }

  //an access by the 68000 or an SH2: the machine brought to its time first
  auto dxId() -> u32 {   //(DRACX_ID=<hex>: an older core's ID word for a test - below 0xd161 SELECT is not given, as step 60; DraculaX docs/192)
    static u32 id = 0;
    if(!id) { id = 0xd261; if(auto e = getenv("DRACX_ID")) { u32 v = (u32)strtoul(e, nullptr, 16); if(v) id = v; } }
    return id;
  }
  auto dxSync() -> void {
    if(cpu.active()) cpu.synchronize(*cartridge);
    else if(m32x.shm.active()) m32x.shm.synchronize(*cartridge);
    else if(m32x.shs.active()) m32x.shs.synchronize(*cartridge);
  }

  static auto dxHave(void* user, s32 lba) -> int {
    auto& d = ((EverDrivePro*)user)->dx; return d.full && (s32)d.have == lba;
  }
  static auto dxSector(void* user, s32 lba, u8* out) -> int {
    auto& d = ((EverDrivePro*)user)->dx;
    if(!d.full || (s32)d.have != lba) return 0;
    ::memcpy(out, d.sec, 2048); d.full = false;   //the CD unit takes the spare
    return 1;
  }

  //the start: the System Card (bank 16's first 256 KB, as the 68000 copied it), the disc's table (FwState's words:
  //first, last, leadout, leadout_control at 12-15, then lba, sectors, pregap, control a track for tracks 0-32)
  auto dxStart() -> void {
    dx.rom.resize(256_KiB);
    for(u32 n : range(128_KiB)) { n16 w = ram[16 << 18 | n]; dx.rom[2 * n] = w >> 8; dx.rom[2 * n + 1] = w; }
    ::memset(dx.tab, 0, sizeof dx.tab);
    dx.tab[0] = dx.cfg[12]; dx.tab[1] = dx.cfg[13]; dx.tab[2] = dx.cfg[14];
    for(u32 t : range(33)) {
      u32* x = dx.tab + 3 + 6 * t; const u32* c = dx.cfg + 16 + 4 * t;
      x[0] = c[0]; x[1] = c[1]; x[2] = c[2]; x[3] = c[3]; x[4] = (c[3] & 4) ? 1 : 0; x[5] = (c[3] & 4) ? 2048 : 2352;
    }
    std::vector<u8> bram;   //DRACX_BRAM=<file> (2 KB): the backup RAM at power-on, for a recording's replay (the cart: zeros)
    if(auto p = getenv("DRACX_BRAM")) if(FILE* f = fopen(p, "rb")) { bram.resize(2048); if(fread(bram.data(), 1, 2048, f) != 2048) bram.clear(); fclose(f); }
    if(bram.empty() && dx.bramSet) bram.assign(dx.bram, dx.bram + 2048);   //(docs/118: what the 68000 wrote to the port)
    dxm_stamp_flag = dxId() == 0xd261;   //(DraculaX docs/200, step 61b: the stamps' bit 15 = written during the display)
    if(!dxm_power(dx.rom.data(), bram.empty() ? nullptr : bram.data(), (const s32*)dx.tab, dxSector, this)) {
      print("[EverDrive PRO] dracx: the disc's table from the load port was not taken\n"); return;
    }
    dxm_feed(dxHave);
    dxReplay();
    if(dxMasks.empty()) dxm_pad_now(dx.pad);
    dx.on = true;
    print("[EverDrive PRO] dracx: the engine started (tracks ", dx.tab[0], "-", dx.tab[1], ", lead-out ", (s32)dx.tab[2], ")\n");
  }

  static auto dxFeedLog(u32 lbl) -> void {   //(DRACX_FEEDLOG=<file>: the sectors fed, in order - written or fetched from chip 1)
    if(auto p = getenv("DRACX_FEEDLOG")) { static FILE* f = fopen(p, "w"); if(f) { fprintf(f, "%u\n", (unsigned)lbl); fflush(f); } }
  }
  //window 7's bank (docs/100 §2): what a read there does and answers (false: the bank's own memory answers)
  auto dxRead7(u32 off, n16& value) -> bool {
    if(off < 0x10000) { dx.lbl = dx.lblHi << 12 | (off >> 4 & 0xfff); dx.full = false; return false; }   //label, low
    if(off >= 0x10000 && off < 0x12000) { dx.lblHi = off >> 4 & 0x1ff; return false; }                  //label, high
    if(off >= 0x20000 && off < 0x30000 && dxId() >= 0xd162 && dxId() < 0xd200) {   //(DraculaX docs/197, step 62: the chip-1 fetch - slot k at chip 1 +
      //0x40000 + k x 2 KB, the launcher's file in banks 16-27; the core reads it into the spare itself in 0.26-0.46 ms,
      //the model at once: the spare full with the label's sector, register word 2 bit 1 never seen)
      u32 base = (16 << 18) + ((off >> 4 & 0xfff) + 128) * 1024;
      for(u32 n : range(1024)) { n16 w = ram[base + n]; dx.sec[2 * n] = w >> 8; dx.sec[2 * n + 1] = w; }
      dx.full = true; dx.have = dx.lbl; dx.c1n++; dxFeedLog(dx.lbl);
      return false;
    }
    if(off >= 0x48000 && off < 0x49000) { dx.pad = off >> 4; if(dxId() < 0xd161) dx.pad &= ~4u;   //(step 60 and before: SELECT never given, map_ssf_dx's dx_btn)
      if(dx.on && dxMasks.empty()) dxm_pad_now(dx.pad); return false; }
    if(off >= 0x40000 && off < 0x40100) {                                                                //the registers
      dxSync();
      if(off >> 1 == 0x40080 >> 1 && !dx.on && dx.armed) dxStart();   //(not before: the 32X's own boot reads the cart there)
      u32 want = dx.on ? (u32)dxm_drive_next() : 0;
      u32 a = dx.on ? dxm_audio() : 0;
      if(off & 0x10) {   //(DraculaX docs/125, step 22: the console diagnostic's words - the model has no PC or edge count: 0)
        u32 k = off >> 1 & 7;
        value = k == 4 ? (n16)(dx.on ? dxm_frame() : 0) : k == 5 ? (n16)want : k == 6 ? (n16)((dx.armed ? 0x8000 : 0) | (dx.on ? 0x4000 : 0))
              : k == 7 ? (n16)dxId() : (n16)0;   //(the core's ID: step 61 - the CD unit's log, SELECT given; DraculaX docs/191)
        return true;
      }
      if(off & 8) value = (n16)a;                                               //word 4: CD-DA's play's start, 15-0
      else if(off & 4) value = off & 2 ? (a >> 31 ? 0x8000 : 0) | (a >> 24 & 3) << 13 | (a >> 16 & 0x1f)   //word 3
                                       : 0;                                     //word 2: the load port's busy bit: never
      else if(off & 2) value = (dx.full && dx.have == want ? 0x8000 : 0) | (want >> 16 & 0x1f);
      else value = (n16)want;
      return true;
    }
    return false;
  }
  auto dxWrite7(u32 off, n1 upper, n1 lower, n16 data) -> void {
    if(off >= 0x60000 && off < 0x60800) {                                       //the sector's 2 KB (command 91)
      u32 b = off & 0x7fe;
      if(upper) dx.sec[b] = data >> 8;
      if(lower) { dx.sec[b + 1] = data; if(b == 0x7fe) { dx.full = true; dx.have = dx.lbl;
        dxFeedLog(dx.lbl); } }   //(the sectors fed, in order: DraculaX docs/171)
    } else if(off >= 0x50000 && off < 0x50800) {                                //the backup RAM (docs/118): bytes 2k, 2k + 1
      u8* b = dx.on ? dxm_bram() : dx.bram; u32 k = off & 0x7fe;
      if(upper) b[k] = data >> 8;
      if(lower) b[k + 1] = data;
      if(!dx.on) dx.bramSet = true;
    } else if(off >= 0x41000 && off < 0x41400) {                                //the load port
      if(!(off & 2)) dx.cfgHi = data;
      else if((off >> 2 & 0xff) == 0xff) dx.armed = (dx.cfgHi << 16 | data) == 0x44584f4e;   //the key, not the CD unit's
      else dx.cfg[off >> 2 & 0xff] = dx.cfgHi << 16 | data;
    }
  }
  //window 6's bank: the video window (docs/96 §5-6) - VRAM's words, then the stamps, the colours, the sprite table,
  //the frame's snapshot
  auto dxRead6(u32 off, n16& value) -> bool {
    if(off >= 0x22000) return false;            //(map_dx's vw_ce: + 0x00000-0x1ffff, + 0x20000-0x21fff)
    if(off >= 0x21800) {                        //(docs/118: the backup RAM - word k: bytes 2k high, 2k + 1 low)
      if(dx.on) dxSync();
      const u8* b = dx.on ? dxm_bram() : dx.bram; u32 k = off & 0x7fe;
      value = b[k] << 8 | b[k + 1]; return true;
    }
    if(!dx.on) { value = 0; return true; }
    dxSync();
    u32 w = off >> 1;
    if(w < 0x10000) value = dxm_vram()[w];
    else if((w -= 0x10000) < 0x400) value = dxm_stamps()[w];
    else if(w < 0x600) value = dxm_colors()[w - 0x400] & 0x1ff;
    else if(w < 0x700) value = dxm_sat()[w - 0x600];
    else if(w < 0x705) value = dxm_snapshot()[w - 0x700];
    else if(w == 0x705) value = dxm_cdlog_wp();                //(DraculaX docs/191: + 0x20e0a, the CD unit's log's write pointer)
    else if(w >= 0x780 && w < 0x800) value = dxm_cdlog()[w & 0x7f];   //(+ 0x20f00-0x20fff: the log, 128 words)
    else if(w >= 0xa00) value = dxm_psg()[w & 0x1ff];   //(DraculaX docs/185: + 0x21400-0x217ff, the PSG's registers kept for the 32X)
    else if(w >= 0x800) value = dxm_lines()[(w & 0xff) * 2 + (w >> 8 & 1)] & (w & 0x100 ? 0x1ff : 0x3ff);   //(docs/105: X, then Y, a line)
    else value = 0;
    return true;
  }

  //GOTX_MASKS / GOTX_HASHES / GOTX_BRAM: as DRACX_* (a recording's pad from power-on, each frame's gotm_hash, the backup RAM)
  inline static std::vector<u16> gxMasks;
  inline static FILE* gxHashes = nullptr;
  static auto gxFrame(void* user, long k) -> void {
    if(gxHashes) { fprintf(gxHashes, "frame %ld hash %08x\n", k, gotm_hash(0)); fflush(gxHashes); }
    if(auto* e = (EverDrivePro*)user; e && e->gx.autorun && gxMasks.empty()) {   //(GoT docs/41: RUN 16 frames in every 512 until the drive is asked)
      if(gotm_drive_next() != e->gx.want0) e->gx.asked = true;
      gotm_pad_now(e->gx.pad | (!e->gx.asked && ((k + 1) & 0x1f0) == 0x180 ? 0x08 : 0x00));
    }
    if(!gxMasks.empty()) gotm_pad(k + 1 < (long)gxMasks.size() ? gxMasks[k + 1] : 0);
    if(auto p = getenv("GOTX_POKE")) { unsigned a, v; if(sscanf(p, "%x,%x", &a, &v) == 2) gotm_base_ram()[a & 0x1fff] = (u8)v; }   //(the recordings' lives poke)
  }
  //a sector from PSRAM chip 1 (the data track from bank 16, the even byte the word's high half: docs/33)
  static auto gxSector(void* user, s32 lba, u8* out) -> int {
    auto* e = (EverDrivePro*)user;
    if(lba < (s32)GxLba0 || lba >= (s32)(GxLba0 + GxSectors)) return 0;
    u32 s = (u32)(lba - GxLba0);   //(docs/38: from sector 992, 64 KB on - the save area's hole at page 4's top)
    u32 w = (GxDataBank << 18) + s * 1024 + (s >= GxPageSectors ? 0x8000 : 0);
    for(u32 n : range(1024)) { n16 v = e->ram[w + n]; out[2 * n] = v >> 8; out[2 * n + 1] = v; }
    return 1;
  }
  auto gxStart() -> void {
    gx.rom.resize(256_KiB);
    for(u32 n : range(128_KiB)) { n16 w = ram[GxScBank << 18 | n]; gx.rom[2 * n] = w >> 8; gx.rom[2 * n + 1] = w; }
    ::memset(gx.tab, 0, sizeof gx.tab);
    gx.tab[0] = gx.cfg[12]; gx.tab[1] = gx.cfg[13]; gx.tab[2] = gx.cfg[14];
    for(u32 t : range(33)) {
      u32* x = gx.tab + 3 + 6 * t; const u32* c = gx.cfg + 16 + 4 * t;
      x[0] = c[0]; x[1] = c[1]; x[2] = c[2]; x[3] = c[3]; x[4] = (c[3] & 4) ? 1 : 0; x[5] = (c[3] & 4) ? 2048 : 2352;
    }
    std::vector<u8> bram;   //(the cart: Mednafen's blank one - gotm_power(NULL); its port is an open contract item, docs/36)
    if(auto p = getenv("GOTX_BRAM")) if(FILE* f = fopen(p, "rb")) { bram.resize(2048); if(fread(bram.data(), 1, 2048, f) != 2048) bram.clear(); fclose(f); }
    if(getenv("GOTX_BRAM_GARBAGE")) { bram.resize(2048); for(u32 n : range(2048)) bram[n] = n & 1 ? 0x0f : 0xff;   //(docs/45: the console's read 0x0FFF)
      gxTrap(4, "backup RAM uninitialised (GOTX_BRAM_GARBAGE), as the cart's sram"); }
    else if(bram.empty()) gxTrap(4, "backup RAM: Mednafen's formatted blank one - the cart's is uninitialised sram (GOTX_BRAM_GARBAGE=1 models it)");
    if(!gotm_power(gx.rom.data(), bram.empty() ? nullptr : bram.data(), (const s32*)gx.tab, gxSector, this)) {
      print("[EverDrive PRO] gotx: the disc's table from the load port was not taken\n"); return;
    }
    gxMasks.clear();
    if(auto p = getenv("GOTX_MASKS")) if(FILE* f = fopen(p, "rb")) { u16 m; while(fread(&m, 2, 1, f) == 1) gxMasks.push_back(m); fclose(f);
      print("[EverDrive PRO] gotx: the pad from ", p, " (", gxMasks.size(), " frames)\n"); }
    if(auto p = getenv("GOTX_HASHES")) gxHashes = fopen(p, "w");
    gotm_on_frame(gxFrame, this);
    gx.want0 = gotm_drive_next();
    if(gxMasks.empty()) gotm_pad_now(gx.pad);
    gx.on = true;
    print("[EverDrive PRO] gotx: the engine started (tracks ", gx.tab[0], "-", gx.tab[1], ", lead-out ", (s32)gx.tab[2], ")\n");
  }
  //bank 26 (docs/36 §2, docs/38): a read; false = map_ssf answers (the bank's memory) - before the key everything is his
  //the core's step modelled (GOTX_STEP, default 19: SELECT given, the step readable; 18 and before: SELECT masked)
  static auto gxStep() -> int { static int st = -1; if(st < 0) { auto p = getenv("GOTX_STEP"); st = p ? atoi(p) : 21; } return st; }
  //GoT docs/58, step 20: the engine started again after 'GTRS' - its reset alone; the memories, the stamps, the frame count go on
  auto gxRestart() -> void {
    if(!gotm_restart()) return;
    gx.want0 = gotm_drive_next(); gx.asked = false; gx.live = false; gx.fell = false;
    if(gxMasks.empty()) gotm_pad_now(gx.pad);
    gx.on = true; gx.again = false;
    print("[EverDrive PRO] gotx: the engine started again (GTRS) at machine frame ", gotm_frame(), "\n");
  }
  auto gxRead(u32 off, n16& value) -> bool {
    if(off >= 0x48000 && off < 0x49000) {   //(map_got: 0 until the start)
      gxPadReads++;
      if(gx.on) { u8 p = off >> 4;
        if(p & 0x04 && gxStep() < 19) { gxTrap(3, "SELECT asked by the SH2: the cart never gives it (RUN + SELECT is the PC Engine's reset; steps 16-18)"); p &= 0xfb; }   //(GoT docs/56, step 19: given - the game's speed change, its CONFIGURATION, its stage select)
        if(p != gx.pad && getenv("GOTX_TRACE")) print("[gotx] pad ", hex(p, 2L), " at machine frame ", gotm_frame(), "\n");
        gx.pad = p; if(gxMasks.empty()) gotm_pad_now(gx.pad); }
      return false;
    }
    if(gxStep() >= 21 && off >= 0x4a000 && off < 0x4b000) { gx.pkBr = off >> 1 & 1; return false; }   //(GoT docs/63, step 21: + 0x4a000 + (m << 1))
    if(gxStep() >= 20 && off >= 0x4d000 && off < 0x4e000) { gx.pkHi = off >> 1 & 0x7ff; return false; }   //(docs/58: the poke port, by reads)
    if(gxStep() >= 20 && off >= 0x4f000 && off < 0x50000) {
      gx.pkA = gx.pkHi << 2 | (off >> 9 & 3);
      if(off & 0x800 && gx.on) { dxSync(); if(gx.pkBr) gotm_bram()[gx.pkA & 0x7ff] = off >> 1; else gotm_base_ram()[gx.pkA & 0x1fff] = off >> 1;
        if(getenv("GOTX_TRACE")) print("[gotx] poke ", hex(gx.pkA, 4L), " <- ", hex(off >> 1 & 0xff, 2L), " at machine frame ", gotm_frame(), "\n"); }
      return false;
    }
    if(!gx.armed) return false;
    if(off >= 0x40000 && off < 0x40100) {
      dxSync();
      if(off >> 1 == 0x40080 >> 1 && !gx.on) { if(gx.again) gxRestart(); else gxStart(); }
      u32 want = gx.on ? (u32)gotm_drive_next() : 0, a = gx.on ? gotm_audio() : 0;
      if(off & 8) value = (n16)a;
      else if(off & 4) value = off & 2 ? (a >> 31 ? 0x8000 : 0) | (a >> 24 & 3) << 13 | (a >> 16 & 0x1f) : (gxStep() >= 19 ? gxStep() / 10 << 12 | gxStep() % 10 << 8 : 0);   //(word 2: the load port's busy bit, never; from step 19 the core's step in its high byte, BCD)
      else if(off & 2) value = (want >> 16 & 0x1f) | (gxStep() >= 20 && gx.on ? gotm_base_ram()[gx.pkA & 0x1fff] << 8 : 0);   //(docs/58: the byte at the poke port's address)
      else value = (n16)want;
      return true;
    }
    if(off >= 0x4e000 && off < 0x4e800) {       //(GoT docs/54, step 18: the sound's write log, + 0x4e400 its write pointer)
      if(!gx.on) { value = 0; return true; }
      dxSync();
      unsigned wp; auto* r = gotm_snd(&wp);
      value = off & 0x400 ? wp : r[off >> 1 & 511];
      return true;
    }
    if(off >= 0x22000) return false;            //(map_got's vw_ce: + 0x00000-0x1ffff, + 0x20000-0x21fff)
    if(!gx.on) { value = 0; return true; }
    dxSync();
    u32 w = off >> 1;
    if(w < 0x400 && gx.pkBr) value = gotm_bram()[2 * w] | gotm_bram()[2 * w + 1] << 8;   //(GoT docs/63: the backup RAM, its even byte low)
    else if(w < 0x10000) value = gotm_vram()[w];
    else if((w -= 0x10000) < 0x400) value = gotm_stamps()[w];
    else if(w < 0x600) value = gotm_colors()[w - 0x400] & 0x1ff;
    else if(w < 0x700) value = gotm_sat()[w - 0x600];
    else if(w < 0x705) value = gotm_snapshot()[w - 0x700];
    else if(w >= 0x800) value = gotm_lines()[(w & 0xff) * 2 + (w >> 8 & 1)] & (w & 0x100 ? 0x1ff : 0x3ff);
    else value = 0;
    return true;
  }
  auto gxWrite(u32 off, n1 upper, n1 lower, n16 data) -> void {
    if(off < 0x41000 || off >= 0x41400) return;   //the load port (the bank's memory written too, as on the cart)
    if(!(off & 2)) gx.cfgHi = data;
    else if((off >> 2 & 0xff) == 0xff) {   //'GTON', or 'GTAR' (GoT docs/41: the core presses RUN itself)
      if((gx.cfgHi << 16 | data) == 0x47545253) {   //'GTRS' (GoT docs/58, step 20): the engine back into its reset; the key stays
        if(gxStep() >= 20 && gx.armed && gx.on) { dxSync(); gx.on = false; gx.again = true; gx.pad = 0; }
        return;
      }
      gx.armed = (gx.cfgHi << 16 | data) == 0x47544f4e || (gx.cfgHi << 16 | data) == 0x47544152;
      gx.autorun = (gx.cfgHi << 16 | data) == 0x47544152;
    }
    else gx.cfg[off >> 2 & 0xff] = gx.cfgHi << 16 | data;
  }

  //SAPX_MASKS / SAPX_HASHES / SAPX_POKES / SAPX_BRAM: a recording's pad from power-on (u16 a frame, taken at each frame's end
  //as tools/m2host/sapm_pc.c does), each frame's sapm_hash, the recording's RAM writes (u32 frame, address, value: below
  //0x2000 base RAM, from 0x2000 CD RAM - sapm_pc's RUN_POKES), the backup RAM at power-on
  inline static std::vector<u16> sxMasks;
  //(Sapphire docs/69: the core's step - 2 (ID 5A02, busy word A2: the line table's Y bit 15) unless SAPX_STEP=1 (fit 4))
  inline static int sxStep = getenv("SAPX_STEP") ? atoi(getenv("SAPX_STEP")) : 2;
  //(Sapphire docs/68, local: the engine's last whole frame, for the harness's screenshot lines - ares_sapx_frame below)
  inline static std::vector<u32> sxPokes;
  inline static FILE* sxHashes = nullptr;
  static auto sxFrame(void* user, long k) -> void {
    auto* e = (EverDrivePro*)user;
    ares_sapx_frame = k;
    if(sxHashes) { fprintf(sxHashes, "frame %ld hash %08x\n", k, sapx::sapm_hash(0)); fflush(sxHashes); }
    if(!sxMasks.empty()) sapx::sapm_pad(k + 1 < (long)sxMasks.size() ? sxMasks[k + 1] : 0);
    for(u32 i = 0; i + 2 < sxPokes.size(); i += 3) if(sxPokes[i] == (u32)(k + 1)) {   //(after this frame's hash, before the next frame)
      u32 a = sxPokes[i + 1];
      if(a < 0x2000) sapx::sapm_base_ram()[a] = (u8)sxPokes[i + 2]; else if(a - 0x2000 < 0x10000) sapx::sapm_cd_ram()[a - 0x2000] = (u8)sxPokes[i + 2];
    }
    if(e && (sapx::sapm_card_flags() & 1) && !(e->sx.flags & 1)) {
      e->sx.flags |= 1;
      e->sxTrap(5, {"the game used what the cart's lean Arcade Card leaves out (sap_ac.sv FULL = 0: control bits 3/5/6, a right shift, a rotate) at machine frame ", k, ": the busy word's bit 2 - the console's card does it wrong"});
    }
  }
  //the sector port's sector, when it is the one the drive reads (the CD unit takes it: the port is empty again)
  static auto sxHave(void* user, s32 lba) -> int { auto& s = ((EverDrivePro*)user)->sx; return s.full && (s32)s.have == lba; }
  static auto sxSector(void* user, s32 lba, u8* out) -> int {
    auto& s = ((EverDrivePro*)user)->sx;
    if(!s.full || (s32)s.have != lba) return 0;
    ::memcpy(out, s.sec, 2048); s.full = false; s.sectors++;
    return 1;
  }
  auto sxStart() -> void {
    sx.rom.resize(256_KiB);
    for(u32 n : range(128_KiB)) { n16 w = ram[SxScBank << 18 | n]; sx.rom[2 * n] = w >> 8; sx.rom[2 * n + 1] = w; }
    ::memset(sx.tab, 0, sizeof sx.tab);
    sx.tab[0] = sx.cfg[12]; sx.tab[1] = sx.cfg[13]; sx.tab[2] = sx.cfg[14];
    for(u32 t : range(33)) {
      u32* x = sx.tab + 3 + 6 * t; const u32* c = sx.cfg + 16 + 4 * t;
      x[0] = c[0]; x[1] = c[1]; x[2] = c[2]; x[3] = c[3]; x[4] = (c[3] & 4) ? 1 : 0; x[5] = (c[3] & 4) ? 2048 : 2352;
    }
    std::vector<u8> bram;   //(Sapphire never uses it - docs/62 section 5; the cart's sram is uninitialised: GoT's GOTX_BRAM_GARBAGE)
    if(auto p = getenv("SAPX_BRAM")) if(FILE* f = fopen(p, "rb")) { bram.resize(2048); if(fread(bram.data(), 1, 2048, f) != 2048) bram.clear(); fclose(f); }
    if(getenv("SAPX_BRAM_GARBAGE")) { bram.resize(2048); for(u32 n : range(2048)) bram[n] = n & 1 ? 0x0f : 0xff; }
    if(!sapx::sapm_power(sx.rom.data(), bram.empty() ? nullptr : bram.data(), (const s32*)sx.tab, sxSector, this)) {
      print("[EverDrive PRO] sapx: the disc's table from the load port was not taken\n"); return;
    }
    {   //the card's 2 MB: what PSRAM chip 1 holds from bank 16 (the core reads and writes it there; Mednafen's card starts at zero)
      u8* c = sapx::sapm_card(); u32 nz = 0;
      for(u32 n : range(1_MiB)) { n16 w = ram[SxCardBank << 18 | n]; c[2 * n] = w >> 8; c[2 * n + 1] = w; if(w) nz++; }
      if(nz) sxTrap(4, {"the Arcade Card's 2 MB (PSRAM chip 1, banks 16-19) hold ", nz, " non-zero words at the start: the game sees what the EverDrive left there (Mednafen's card is all zero) - clear them before the key"});
    }
    sxMasks.clear(); sxPokes.clear();
    if(auto p = getenv("SAPX_MASKS")) if(FILE* f = fopen(p, "rb")) { u16 m; while(fread(&m, 2, 1, f) == 1) sxMasks.push_back(m); fclose(f);
      print("[EverDrive PRO] sapx: the pad from ", p, " (", sxMasks.size(), " frames)\n"); }
    if(auto p = getenv("SAPX_POKES")) if(FILE* f = fopen(p, "rb")) { u32 v; while(fread(&v, 4, 1, f) == 1) sxPokes.push_back(v); fclose(f); }
    if(auto p = getenv("SAPX_HASHES")) sxHashes = fopen(p, "w");
    sapx::sapm_on_frame(sxFrame, this);
    sapx::sapm_feed(sxHave);
    if(sxMasks.empty()) sapx::sapm_pad_now(sx.pad);
    sx.on = true;
    print("[EverDrive PRO] sapx: the engine started (tracks ", sx.tab[0], "-", sx.tab[1], ", lead-out ", (s32)sx.tab[2], ")\n");
  }
  auto sxRestart() -> void {   //(GoT docs/58: the engine started again after 'GTRS' - its reset alone; the memories go on)
    if(!sapx::sapm_restart()) return;
    sx.live = false; sx.fell = false;
    if(sxMasks.empty()) sapx::sapm_pad_now(sx.pad);
    sx.on = true; sx.again = false;
    print("[EverDrive PRO] sapx: the engine started again (GTRS) at machine frame ", sapx::sapm_frame(), "\n");
  }
  //bank 26: a read; false = map_ssf answers (the bank's memory) - before the key everything is his but the ports' reads
  auto sxRead(u32 off, n16& value) -> bool {
    if(off >= 0x48000 && off < 0x49000) {   //the pad (map_got: 0 until the start; SELECT given)
      if(sx.on) { u8 p = off >> 4;
        if(p != sx.pad && getenv("SAPX_TRACE")) print("[sapx] pad ", hex(p, 2L), " at machine frame ", sapx::sapm_frame(), "\n");
        sx.pad = p; if(sxMasks.empty()) { dxSync(); sapx::sapm_pad_now(sx.pad); } }
      return false;
    }
    if(off >= 0x4d000 && off < 0x4e000) { sx.pkAh = off >> 1 & 0x7ff; return false; }   //the poke port: the address's bits 12-2
    if(off >= 0x4f000 && off < 0x50000) {   //its bits 1-0 and, with bit 11, the byte in bits 8-1 written there
      sx.pkA = sx.pkAh << 2 | (off >> 9 & 3);
      if(off & 0x800 && sx.on) { dxSync(); u8 d = off >> 1;
        if(sx.pkHi & 8) sapx::sapm_cd_ram()[(sx.pkHi & 7) << 13 | sx.pkA] = d;   //(Sapphire docs/63: CD RAM, through the CPU's write path)
        else sapx::sapm_base_ram()[sx.pkA & 0x1fff] = d;
        if(getenv("SAPX_TRACE")) print("[sapx] poke ", sx.pkHi & 8 ? "CD RAM " : "base RAM ", hex(sx.pkHi & 8 ? (sx.pkHi & 7) << 13 | sx.pkA : sx.pkA, 4L), " <- ", hex(d, 2L), "\n"); }
      return false;
    }
    if(off >= 0x43000 && off < 0x44000) { if(sx.on) sx.pkHi = off >> 1 & 15; return false; }   //h
    if(off >= 0x42000 && off < 0x43000) {   //the peek: the address's bits 1-0; CD RAM's byte read when h says CD RAM
      sx.pkA = sx.pkAh << 2 | (off >> 1 & 3);
      if(sx.pkHi & 8 && sx.on) { dxSync(); sx.prQ = sapx::sapm_cd_ram()[(sx.pkHi & 7) << 13 | sx.pkA]; sx.prV = true; }
      return false;
    }
    if(off >= 0x46000 && off < 0x47000) { if(sx.on) { sx.sec[sx.spN & 2047] = off >> 1; sx.spN++; } return false; }   //a byte, in order
    if(off >= 0x47000 && off < 0x48000) {
      if(!sx.on) return false;
      if(off & 0x800) { sx.full = true; sx.have = sx.spLba;   //the sector's end: the CD unit may take it
        if(sx.spN != 2048) sxTrap(6, {"a sector given with ", sx.spN, " bytes, not 2,048 (LBA ", sx.spLba, ")"}); }
      else { dxSync(); sx.spLba = (u32)sapx::sapm_drive_next(); sx.spN = 0; sx.full = false; }   //a sector's start, at the LBA wanted now
      return false;
    }
    if(!sx.armed) return false;
    if(off >= 0x40000 && off < 0x40100) {
      dxSync();
      if(off >> 1 == 0x40080 >> 1 && !sx.on) { if(sx.again) sxRestart(); else sxStart(); }
      u32 want = sx.on ? (u32)sapx::sapm_drive_next() : 0, a = sx.on ? sapx::sapm_audio() : 0;
      bool need = !(sx.full && sx.have == want);
      if(off & 0x10) value = (n16)(sx.prQ << 8 | (sx.prV ? 0x80 : 0));                     //the CD RAM peek: {byte, valid, busy 0}
      else if(off & 8) value = (n16)a;                                                       //CD-DA's play's start, 15-0
      else if(off & 4) value = off & 2 ? (n16)((a >> 31 ? 0x8000 : 0) | (a >> 24 & 3) << 13 | (a >> 16 & 0x1f))
                                       : (n16)((sxStep >= 2 ? 0xa200 : 0xa100) | (sx.on ? sapx::sapm_card_flags() & 1 : 0) << 2 | (need ? 2 : 0));   //the busy word
      else if(off & 2) value = (n16)((want >> 16 & 0x1f) | (sx.on ? sapx::sapm_base_ram()[sx.pkA & 0x1fff] << 8 : 0));
      else value = (n16)want;
      return true;
    }
    if(off >= 0x4e000 && off < 0x4e800) {       //the sound's write log, + 0x4e400 its write pointer
      if(!sx.on) { value = 0; return true; }
      dxSync();
      unsigned wp; auto* r = sapx::sapm_snd(&wp);
      value = off & 0x400 ? (n16)wp : (n16)r[off >> 1 & 511];
      return true;
    }
    if(off >= 0x22000) return false;            //(the video window: + 0x00000-0x1ffff, + 0x20000-0x21fff)
    if(!sx.on) { value = 0; return true; }
    dxSync();
    u32 w = off >> 1;
    if(w < 0x10000) value = sapx::sapm_vram()[w];
    else if((w -= 0x10000) < 0x400) value = sapx::sapm_stamps()[w];
    else if(w < 0x600) value = sapx::sapm_colors()[w - 0x400] & 0x1ff;
    else if(w < 0x700) value = sapx::sapm_sat()[w - 0x600];
    else if(w < 0x705) value = sapx::sapm_snapshot()[w - 0x700];
    else if(w >= 0x800) value = sapx::sapm_lines()[(w & 0xff) * 2 + (w >> 8 & 1)] & (w & 0x100 ? (sxStep >= 2 ? 0x81ff : 0x1ff) : 0x3ff);   //(Sapphire docs/69: core step 2 - Y bit 15, the line's sprites off)
    else value = 0;
    return true;
  }
  auto sxWrite(u32 off, n1 upper, n1 lower, n16 data) -> void {
    if(off < 0x41000 || off >= 0x41400) return;   //the load port (the bank's memory written too, as on the cart)
    if(!(off & 2)) sx.cfgHi = data;
    else if((off >> 2 & 0xff) == 0xff) {
      u32 key = sx.cfgHi << 16 | data;
      if(key == 0x47545253) { if(sx.armed && sx.on) { dxSync(); sx.on = false; sx.again = true; sx.pad = 0; } return; }   //'GTRS'
      sx.armed = key == 0x47544f4e || key == 0x47544152;   //'GTON' ('GTAR' too: the core takes it, without the auto-RUN)
    }
    else sx.cfg[off >> 2 & 0xff] = sx.cfgHi << 16 | data;
  }
  //The CD32X cart compositor (CD32X-BootCamp cartfx/; in main since v1.11, 16 Nov 2026): the configurations 'cartfx-hur',
  //'cartfx-oj', 'cartfx-stx' - Hurrican, Jazz REV, SuperTux REV - and 'cartfx-hur8', 'cartfx-oj8', 'cartfx-stx8', the
  //same with the PSRAM read in 8 clocks, not 5 (v2.3's PSRAM_T: counter 9, and the estimate's word time); v2.1 and
  //v2.2 ('cartfx-<game>-v22') read in 5 and have no counter 9 (it reads 0) (the .rbf's SHA-256 above, or a
  //mega-pro.rbf.ares naming one). krikzz's map_ssf until the key; then SH2 reads of cart
  //0x3E0000-0x3FFFFF are the engine's, answered by its reference model (board/cartfx/cartfx.c: the C the engine was
  //checked against in Verilator, word for word).
  //Its time: a GO keeps the engine busy for the model's estimate of cfx_core.sv (cfx_t est) x CARTFX_SPEED percent
  //(110 by default since 29 Nov 2026: CFXTEST 4 with Hurrican's v4 core on the console took 0.88-0.93 of the estimate
  //x 120, the default before), an UPLOAD (PSRAM -> SRAM) for CARTFX_UPLOAD_NS a word (125 by default: CFXTEST 4's
  //check 3, 4.1 ms more for its 32,768 words on the console; the model copies at once); the SH2's reads of the window
  //cost what ARES_32X_TIMING=everdrive gives a cart read (CFXTEST 4's copy out of it: 38.0 / 36.6 / 31.2 ms with word /
  //long / cached reads, the console 38.1 / 36.2 / 28.3 - README-CD32X.md), and the words sent meanwhile wait in the cart's queue
  //(1,024 words, FULL from 768), so SHOW takes effect when the cart's would. Traps ("[cartfx TRAP]"): words lost to a
  //full queue; the 68000 writing the cart while the engine composes (it reads the PSRAM then). Its SRAM starts with a
  //pattern, as the cart's starts with garbage. CARTFX_TRACE=1 prints each GO. Not modelled: the save state, the
  //engine's accesses done again (counters 5 and 6 stay 0). A green run here is never a console pass.
  MDPlus mdp;   //(the EverDrive's MD+: mdp.hpp)
  bool cfxOn = false;
  cfx_t cfx = {};
  std::vector<uint16_t> cfxSram;
  u16 cfxQ[1024] = {};           //the cart's queue while the engine is busy
  u32 cfxQr = 0, cfxQn = 0;
  u64 cfxBusy = 0;               //the engine is busy until this time (cfxNow(): nanoseconds)
  u64 cfxLost = 0;
  bool cfxSaid = false;
  auto cfxTrap(u32 kind, const string& what) -> void { coreTrap(TrapCartfx, kind, what); }
  auto cfxNow() -> u64 {   //nanoseconds since power-on
    u64 c = cpu.active() ? cpu.clock() : m32x.shm.active() ? m32x.shm.clock() : m32x.shs.active() ? m32x.shs.clock() : cpu.clock();
    return c / Scheduler::NanoUnits + scheduler.reducedNs();
  }
  static auto cfxPsram(void* ctx, uint32_t a) -> uint8_t {   //the engine's PSRAM: the cart's 16 MB, byte address
    auto& self = *(EverDrivePro*)ctx;
    n16 w = self.ram[(a & 0xffffff) >> 1];
    return a & 1 ? (u8)w.byte(0) : (u8)w.byte(1);
  }
  static auto cfxPercent() -> u64 {
    static u64 p = [] { auto e = getenv("CARTFX_SPEED"); return e && atoi(e) > 0 ? (u64)atoi(e) : (u64)110; }();
    return p;
  }
  auto cfxReset() -> void {
    u16 key1 = rbfModel.beginsWith("cartfx-oj") ? CFX_KEY1_OJ : rbfModel.beginsWith("cartfx-stx") ? CFX_KEY1_STX : CFX_KEY1_HUR;
    u8 id = rbfModel.beginsWith("cartfx-oj") ? CFX_ID_OJ : rbfModel.beginsWith("cartfx-stx") ? CFX_ID_STX : CFX_ID_HUR;
    cfx.psram = &EverDrivePro::cfxPsram; cfx.sram = cfxSram.data(); cfx.ctx = this;
    cfx.psram_t = rbfModel.endsWith("8") ? 8 : 5;   //(kept by cfx_reset)
    cfx_reset(&cfx, key1, id);
    cfxQr = cfxQn = 0; cfxBusy = 0; cfxLost = 0; cfxSaid = false;
  }
  //a word into the engine, at the time it takes it: a GO keeps it busy for its estimate from then
  auto cfxFeed(u16 w, u64 start) -> void {
    u16 frames = cfx.cnt[1];
    uint16_t v;
    //an UPLOAD's last word: the engine copies its words from the PSRAM to the SRAM before it takes another
    bool upload = cfx.ncmd == 5 && cfx.need == 6 && (cfx.cmd[0] >> 10 & 15) == CFX_OP_UPLOAD && !(w & CFX_START);
    cfx_read(&cfx, CFX_CMD_BASE + 2u * w, &v);
    if(upload) {
      static u64 ns = [] { auto e = getenv("CARTFX_UPLOAD_NS"); return e ? (u64)atoi(e) : (u64)125; }();
      cfxBusy = start + (u64)(w & 0x1fff) * ns;
    }
    if(cfx.cnt[1] != frames) {
      u64 clocks = (u64)cfx.est * cfxPercent() / 100;
      cfx.cnt[4] = (u16)min<u64>(clocks / 64, 0xffff);
      cfxBusy = start + clocks * 20;   //(50 MHz: 20 ns a clock)
      if(getenv("CARTFX_TRACE")) print("[cartfx] GO ", cfx.cnt[1], ": ", cfx.cnt[2], " cells, ", cfx.cnt[3], " sprites, busy ",
        (u32)(clocks / 50), " us from ", start / 1000, " us (now ", cfxNow() / 1000, ")\n");
    }
  }
  //the words the queue holds go in once the engine is free, each when the one before it is done
  auto cfxDrain(u64 now) -> void {
    while(cfxQn && cfxBusy <= now && cfx.on) {
      u16 w = cfxQ[cfxQr]; cfxQr = (cfxQr + 1) & 1023; cfxQn--;
      cfxFeed(w, cfxBusy);
    }
    if(!cfx.on) cfxQn = 0;
  }
  //an SH2 read of cart 0x3E0000-0x3FFFFF: true when the engine answers it
  auto cfxRead(u32 a, n16& value) -> bool {
    a &= 0x3ffffe;
    uint16_t v;
    if(!cfx.on) {   //off: the mapper answers; the engine watches for its key
      if(!cfx_read(&cfx, a, &v)) return false;
      cfxQr = cfxQn = 0; cfxBusy = 0;
      if(!cfxSaid) { cfxSaid = true; print("[EverDrive PRO] cartfx: the key - the engine is on (ID ", hex(cfx.id, 2L), ")\n"); }
      value = v; return true;
    }
    u64 now = cfxNow();
    cfxDrain(now);
    if(!cfx.on) return false;
    if(a < CFX_CMD_BASE) { cfx_read(&cfx, a, &v); value = v; return true; }   //the shown picture
    u16 w = (a - CFX_CMD_BASE) >> 1;
    if(w >= 0x2000) {
      if(!cfxQn && cfxBusy <= now) cfxFeed(w, now);
      else if(cfxQn == 1024) { cfx.cnt[7] = (u16)++cfxLost; cfxTrap(0, {"a word lost: the cart's queue was full (1,024 words) - wait while the status says FULL (bit 1)"}); }
      else { cfxQ[(cfxQr + cfxQn) & 1023] = w; cfxQn++; }
      if(!cfx.on) { print("[EverDrive PRO] cartfx: OFF - the mapper's again\n"); cfxSaid = false; value = (u16)(cfx.id << 8); return true; }
    }
    if(w >= 1 && w < 16) {
      cfx.cnt[8] = CFX_KEY2; cfx.cnt[9] = rbfModel.endsWith("-v22") ? 0 : (u16)cfx.psram_t;
      value = cfx.cnt[w]; return true;
    }
    v = (uint16_t)(cfx.id << 8 | (cfx.shown ? CFX_ST_SHOWN : 0) | (cfx.err ? CFX_ST_ERR : 0));
    if(cfxQn || cfxBusy > now) v |= CFX_ST_BUSY;
    if(getenv("CARTFX_TRACE") && (v & CFX_ST_BUSY) && cfxBusy > now + 100'000'000) print("[cartfx] busy for more than 100 ms\n");
    if(cfxQn >= 768) v |= CFX_ST_FULL;
    value = v;
    return true;
  }

  //DevilutionCD32X FX (MicroNut99/DevilutionCD32X fpga/rtl: dvfx_core.sv, dvfx_glue.sv, map_dvfx.sv; FX_04.md): the 'dvfx'
  //configuration (a mega-pro.rbf.ares naming it: the fit's .rbf changes with every build). krikzz's map_ssf until the key -
  //command-port reads of the words 0x4456, 0x4658, 0x0F01 - then the SH2s' reads of cart 0x3C0000-0x3FFFFF are the
  //renderer's: 0x3C0000-0x3D17FF the finished picture (320 x 224, two pixels a word, the left one in bits 15-8; the bank
  //the renderer is not drawing), 0x3DFFF0 the status ([15:8] words taken mod 256, [7:4] pictures finished mod 16, [2] the
  //queue three-quarters full, [1] on, [0] busy), 0x3E0000 + 2w the command port (the word w, 16 bits). The words are drawn
  //by the game's own model (board/dvfx/fxm: the C the core was checked against in Verilator, to the pixel), reading the
  //cart's PSRAM by byte address (24 bits: the core's bits above go nowhere on the cart, so an address there wraps).
  //Its time: each picture keeps the renderer busy DVFX_FRAME_US microseconds from its FRAME (15,000 by default: the RTL's
  //median with the SRAM's queue and the console's picture reads, FX_03.md - an estimate, not the console's); the words
  //sent meanwhile wait in the cart's queue (1,024, three-quarters full from 768), and the picture window shows the
  //previous picture until the time is up. Traps ("[dvfx TRAP]"): a word lost to a full queue; a command word that is no
  //command; a PSRAM read at 0xE00000 or above (banks 28-31, never used: bank 31 is the EverDrive's save RAM); a read of the
  //PSRAM the MCU is filling from the SD card. Not modelled: the reads done again (the console's and the MCU's), the
  //renderer's time per command. DVFX_TRACE=1 prints each picture. A green run here is never a console pass.
  bool dvOn = false;                        //rbfModel == "dvfx" or "dvfx2"
  //DevilutionCD32X FX's sound-effects core (fpga/sfx, DVFX 12): the 'dvfx2' configuration - the renderer above and,
  //beside it, eight voices of IMA ADPCM from the second PSRAM (after DOOM CD32X's doomsfx). Console reads of cart
  //0x3DC000 + 2b send the byte b, of 0x3DC200 + 2k read status word k; the sound: the model (dvfx/dvsfx, equal to the
  //core sample for sample in Verilator), 44,100 Hz. DVSFX_LOG=n prints the first n command bytes.
  bool dsOn = false;                        //rbfModel == "dvfx2" or "dvfx3"
  bool dsKit3 = false;                      //"dvfx3": the core's kit 3 (the music stream; DVFX 22) - "dvfx2" answers as kit 2
  dvsfx_t* ds = nullptr;
  //"dvfx5": the store (fpga/st, DVFX 42): reads of 0x3DC400 + 2b send the byte b (A0 lo mid hi: the pointer; A1 nlo nhi
  //d...: n bytes from it on; A2 p: the window's page), 0x3DC600 + 2k status word k, 0x3D4000-0x3DBFFF the window
  //(32 KB of the 256). A byte is there at once: the core's queue is not modelled - it never says busy here.
  bool stOn = false;
  struct St {
    int op = 0, got = 0, page = 0; u32 ptr = 0, cnt = 0, bytes = 0, bad = 0;
    std::vector<u8> mem = std::vector<u8>(256 * 1024);
  } st;
  //"dvfx4": the lights' core (fpga/lt): reads of 0x3DC800 + 2b send the byte b (B0 x0 y0: a new window; B1 x y r off:
  //a light), 0x3DCA00 + 2k status word k, 0x3DCC00 + 2w the window's word w. The window is the model's (dvfx/dvlt),
  //made at once; its TIME is the core's own (29 Dec 2026): status word 2 bit 15 says busy for 264 clocks of 50 MHz
  //after B0 (the window cleared) and 16.2 clocks a cell of the model's work for each light, one after another as the
  //core's queue has them - fitted to fpga/lt/sim's Verilator run of dvlt_core.sv, 400 single lights: clocks = 16.21 x
  //cells - 256 (a light of radius 10: ~9,550 clocks, 0.19 ms; worst residual 1,150 clocks). The owner's console, kit 41
  //(video of 28 Dec 2026): the game's count of status reads a window (the timing line's LT x/n) 205 in the town,
  //878-1,185 in the dungeon; without this it was 0 here. DVLT_BUSY=0 turns it off.
  bool ltOn = false;
  struct Lt {
    int op = 0, got = 0; u8 a[3] = {};
    int x0 = 0, y0 = 0, n = 0; bool dirty = true;
    dvlt_light l[DVLT_MAXLIGHTS];
    uint8_t win[DVLT_W * DVLT_W];
    u32 cmds = 0, bad = 0; long cells = 0;
    u64 busyUntil = 0;   //(cfxNow's nanoseconds)
    bool timed = !getenv("DVLT_BUSY") || atoi(getenv("DVLT_BUSY"));
  } lt;
  std::vector<uint16_t> dsBank;             //the second PSRAM's words (cart 0x800000 on), as the MCU's copies leave them
  Node::Audio::Stream oxStream;             //orfx kit 15
  f64 oxOwed = 0;
  Node::Audio::Stream dsStream;
  f64 dsOwed = 0;
  struct Dv {
    bool on = false; u8 key = 0;
    std::vector<u16> cmd;                   //the command being gathered
    u16 q[1024] = {}; u32 qr = 0, qn = 0;
    u64 busy = 0;                           //drawing the last picture until (ns)
    u32 fed = 0;                            //FRAME commands run
    u8 words = 0;
    u64 lost = 0;
  } dv;
  Fxm* dvM = nullptr;
  std::vector<u8> dvMem;                    //the PSRAM as bytes, big-endian, as the renderer reads it
  auto dvTrap(u32 kind, const string& what) -> void {
    static u32 said = 0;
    if(said & 1 << kind) return;
    said |= 1 << kind;
    print("[dvfx TRAP] ", what, "\n");
  }
  auto dvSync() -> void {                   //the byte copy from the cart's PSRAM
    dvMem.resize(0x2000000);   //(16 MB, then 16 MB of zeros: a renderer run off its script reads far past an address)
    for(u32 n : range(0x800000)) { n16 w = ram[n]; dvMem[2 * n] = w >> 8; dvMem[2 * n + 1] = (u8)w; }
  }
  auto dvPoke(u32 word) -> void {
    if(word >= 0x800000 || dvMem.empty()) return;
    n16 w = ram[word]; dvMem[2 * word] = w >> 8; dvMem[2 * word + 1] = (u8)w;
  }
  static auto dvSrc(void* ctx, uint32_t a) -> const uint8_t* {
    auto& self = *(EverDrivePro*)ctx;
    if(a >= 0xe00000) self.dvTrap(0, {"the renderer read the PSRAM at ", hex(a, 8L), ": banks 28-31 are never used, and the cart's address has 24 bits (above it wraps)"});
    if(self.edio.copying() && (a & 0xffffff) - self.edio.copyAddr < self.edio.copyLen)
      self.dvTrap(1, {"the renderer read ", hex(a & 0xffffff, 6L), " while the SD card's copy was writing there"});
    return self.dvMem.data() + (a & 0xffffff);
  }
  auto dvReset() -> void {
    if(!dvM) dvM = new Fxm;
    fxm_init(dvM);
    dvM->src = &EverDrivePro::dvSrc; dvM->ctx = this; dvM->be = true; dvM->map_be = true; dvM->target = nullptr;
    for(u32 n : range(2 * FXM_W * FXM_H)) dvM->bank[n / (FXM_W * FXM_H)][n % (FXM_W * FXM_H)] = (u8)(n * 0x9e37 >> 8);   //(the SRAM starts with garbage)
    dv = {};
  }
  static auto dvFrameNs() -> u64 {
    static u64 ns = [] { auto e = getenv("DVFX_FRAME_US"); return (e && atoi(e) > 0 ? (u64)atoi(e) : (u64)15000) * 1000; }();
    return ns;
  }
  //a word into the renderer, at the time it takes it
  auto dvFeed(u16 w, u64 start) -> void {
    dv.cmd.push_back(w);
    u32 op = dv.cmd[0] >> 8, n = dv.cmd.size();
    if(op == 0 || op >= FXO_N) {
      dvTrap(2, {"the word ", hex(dv.cmd[0], 4L), " is no command (op ", op, "): the renderer runs off its script - every word after it is read wrong"});
      dv.cmd.clear(); return;
    }
    if((op == FXO_TILE && n < 4) || (op == FXO_CELL && n < 3)) return;
    if((int)n < fxm_len(dv.cmd.data())) return;
    fxm_run(dvM, dv.cmd.data(), (int)n);
    dv.cmd.clear();
    if(op == FXO_FRAME) {
      dv.fed++;
      dv.busy = start + dvFrameNs();
      if(getenv("DVFX_TRACE")) print("[dvfx] picture ", dv.fed, " from ", start / 1000, " us\n");
    }
  }
  auto dvDrain(u64 now) -> void {
    while(dv.qn && dv.busy <= now) {
      u16 w = dv.q[dv.qr]; dv.qr = (dv.qr + 1) & 1023; dv.qn--;
      dvFeed(w, max(dv.busy, now - 1));
    }
  }
  //an SH2 read of cart 0x3C0000-0x3FFFFF: true when the renderer answers it
  auto dvRead(u32 a, n16& value) -> bool {
    a &= 0x3ffffe;
    if(!dv.on) {   //off: the mapper answers; the glue watches the command port for its key
      if(a < 0x3e0000) return false;
      u16 w = (a - 0x3e0000) >> 1;
      if(dv.key == 0 && w == 0x4456) dv.key = 1;
      else if(dv.key == 1 && w == 0x4658) dv.key = 2;
      else if(dv.key == 2 && w == 0x0f01) {
        dv.key = 0; dv.on = true;
        dvSync();
        print("[EverDrive PRO] dvfx: the key - the renderer is on\n");
      }
      else dv.key = w == 0x4456 ? 1 : 0;
      return false;
    }
    u64 now = cfxNow();
    dvDrain(now);
    bool shown = now >= dv.busy;           //the last FRAME's picture is finished
    if(a >= 0x3e0000) {                    //a command word
      u16 w = (a - 0x3e0000) >> 1;
      if(dv.qn == 1024) { dv.lost++; dvTrap(3, {"a word lost: the cart's queue was full (1,024 words) - wait while the status says three-quarters full (bit 2)"}); }
      else {
        dv.words++;
        if(!dv.qn && dv.busy <= now) dvFeed(w, now);
        else { dv.q[(dv.qr + dv.qn) & 1023] = w; dv.qn++; }
      }
      value = 0; return true;               //(the glue puts the SRAM's word there)
    }
    if(a >= 0x3dfff2 && a < 0x3e0000) { value = 0; return true; }   //(the core's counters: not modelled - 0)
    if(a >= 0x3dfff0) {
      u32 frames = dv.fed - (shown || !dv.fed ? 0 : 1);
      value = (u16)(dv.words << 8 | (frames & 15) << 4 | (dv.qn >= 768 ? 4 : 0) | 2 | (dv.qn || !shown ? 1 : 0));
      return true;
    }
    u32 k = a - 0x3c0000;
    if(k >= FXM_W * FXM_H) { value = 0; return true; }
    const u8* b = dvM->bank[shown ? dvM->cur ^ 1 : dvM->cur];
    value = (u16)(b[k] << 8 | b[k + 1]);
    return true;
  }
  static auto edioBulk(void* ctx, u32 addr, const u8* d, u32 n) -> void {   //the MCU's copy from the SD card into the PSRAM
    auto& self = *(EverDrivePro*)ctx;
    if(addr >= 0x1830000 && addr < 0x1840000) {   //krikzz's "mapper io" space: no memory chip. dvfx3 (the sound core's
      //kit 3, DVFX 22): the music's ring, a byte an address (fpga/rtl/map_dvfx.sv); any other configuration: nothing
      if(self.dsOn && self.dsKit3) for(u32 i : range(n)) dvsfx_ring_write(self.ds, addr - 0x1830000 + i, d[i]);
      else print("[edio TRAP] the SD card's copy to ", hex(addr, 7L), " (mapper io): this configuration takes nothing there\n");
      return;
    }
    if((addr >> 23 & 3) == 2) {   //the MCU's 0x1000000: the SRAM chip (512 KB) - doomsfx kit 5's stream ring, not the PSRAM
      if(!self.dmRing.empty()) for(u32 i : range(n)) {
        u32 b = (addr + i) & 0x7ffff; uint16_t& w = self.dmRing[b >> 1];
        if(b & 1) w = (uint16_t)((w & 0xff00) | d[i]); else w = (uint16_t)((w & 0x00ff) | d[i] << 8);
      }
      return;
    }
    for(u32 i : range(n)) {
      u32 b = (addr + i) & 0xffffff; n16& w = self.ram[b >> 1];
      if(b & 1) w.byte(0) = d[i]; else w.byte(1) = d[i];
      if(!self.dvMem.empty()) self.dvMem[b] = d[i];
      if(b >= 0x800000 && !self.dsBank.empty()) self.dsBank[(b - 0x800000) >> 1] = (u16)w;
      if(b >= 0x800000 && !self.dmBank.empty()) self.dmBank[(b - 0x800000) >> 1] = (u16)w;
    }
    self.invalidate(addr & 0xffffff, n);
    if((addr & 0xffffff) + n > 0xe00000) print("[edio TRAP] the SD card's copy reached ", hex(addr + n, 6L), ": banks 28-31 are never used\n");
  }
  static auto edioFetch(void* ctx, u32 addr, u8* d, u32 n) -> void {   //the MCU's copy from the PSRAM to the SD card (FWR_MEM)
    auto& self = *(EverDrivePro*)ctx;
    if((addr >> 23 & 3) == 2) {   //(the SRAM chip: doomsfx's ring)
      for(u32 i : range(n)) { u32 b = (addr + i) & 0x7ffff; u16 w = self.dmRing.empty() ? 0 : self.dmRing[b >> 1]; d[i] = b & 1 ? w & 0xff : w >> 8; }
      return;
    }
    for(u32 i : range(n)) { u32 b = (addr + i) & 0xffffff; d[i] = b & 1 ? self.ram[b >> 1].byte(0) : self.ram[b >> 1].byte(1); }
  }
  static auto edioNow(void* ctx) -> u64 { return ((EverDrivePro*)ctx)->cfxNow() / 1000; }

  //Mega Man X CD32X (MicroNut99/MegaManX_CD32X fpga/mapper/map_mmx, its docs/05-06): the 'mmx' configuration (a
  //mega-pro.rbf.ares naming it: the fit's .rbf changes with every build) - krikzz's map_ssf until the key 'MXON' (bank 26 +
  //0x41000, word 0xFF, the 68000's write: command 101), then bank 26 is the core's window: + 0x00000-0x1BFFF the locked
  //picture (256 x 224 BGR555), + 0x40000 the registers (0 the newest picture's frame, 1 the newest picture 0-2 / 3 none, 2
  //pictures made, 3 the sound log's pointer, 4 the ID 0x4D58, 5 ticks held), + 0x40080 the start, + 0x40100 + 2b the lock,
  //+ 0x60000 + 2 x buttons the pad (B Y Sel St Up Dn Lt Rt A X L R = bits 0-11). The SNES is the repo's reference, run as a
  //process: MMX_REF=<tools/ref's mx_ref, built with build.sh> - "mx_ref <ROM> --serve" - fed the ROM as the cart holds it
  //(banks 16-19: PSRAM chip 1 from 0), a frame each 357,368 SNES master clocks of the cart's time, its picture into a buffer
  //that is neither the newest nor the locked one (mmx_eng.sv's rule). Not modelled: the engine's held ticks (the SNES runs
  //exactly at real time here), the sound log (empty). Traps ("[mmx TRAP]"): a console access to PSRAM chip 1 (banks 16-30)
  //after the start (the engine owns it); a picture read with no picture locked. A green run here is never a console pass.
  bool mxOn = false;                       //rbfModel == "mmx" (fit 6) or "mmx5" (fit 5)
  bool mxFit6 = false;
  bool mxFit7 = false;
  bool mxFit8 = false;
  bool mxSt2 = false, mxCoarse = false;
  u16 mxSumHi[3][224] = {};
  bool mxSt3 = false, mxKeep = false, mxFresh = true, mxKovf = false; u32 mxGen = 0, mxKn = 1; std::vector<u16> mxKnum = std::vector<u16>(32768, 0); u16 mxKpal[256] = {};
  //(st4, Super Turrican 2 docs/24: fit 13 - the Genesis plane: the SNES's layers masked by + 0x40400 + (m << 1); its VRAM
  //at + 0x20000 + 2w, CGRAM at + 0x4A000 + 2i, 16 register words at + 0x4A200 (docs/24's table), the tiles written (VRAM
  //word address >> 4) as bits at + 0x4C000 + 2i (128 words, a read clears its word; docs/25), each frame's 16 register words
  //at + 0x50000 + (f & 7) x 0x800. The fit word 0x530D)
  bool mxSt4 = false; u8 mxBgMask = 0x1f; std::vector<u16> mxVram = std::vector<u16>(32768, 0);
  u16 mxCg[256] = {}, mxRegs[16] = {}, mxDirty[128] = {};   //(fit 13: a bit a VRAM tile written - word i bit b: tile 16i + b; a read returns a word and clears it)
  u16 mxRing[8][912] = {};   //(each SNES frame's 16 register words + BG1 H, BG2 H, BG1 V, BG2 V a line, by the frame's low 3 bits: + 0x50000 + k x 0x800)
  bool mxFit9 = false;                      //(fit 9, docs/11: the picture as runs too, at + 0xE400; their count at + 0xE202)                      //(fit 8, docs/08: register word 7 the song word; the sound log filled)
  u16 mxMus = 0, mxLog[512] = {}; u32 mxLogWp = 0; std::vector<u16> mxQ; u32 mxQd = 0, mxSlice = 0;                      //(fit 7, docs/07: 8 bits a pixel, its palette at + 0xE000, the count at + 0xE200)
  struct Mx {
    bool armed = false, on = false; u16 cfgHi = 0;
    u16 pad = 0;
    bool hold = false, reset = false; u16 pokeA = 0; std::vector<u8> pokes;   //(fit 6, docs/06: the menu's hold, reset, pokes)
    u32 lock = 3, front = 3, wbuf = 0;
    u16 frontFrame = 0, frames = 0;
    FILE* to = nullptr; FILE* from = nullptr; int pid = 0;
    bool dead = false, said = false;
  } mx;
  std::vector<u16> mxPic;                  //the three pictures, 57,344 words each
  static constexpr u32 MxBank = 26, MxFrame = 1364 * 262;
  auto mxTrap(u32 kind, const string& what) -> void {
    static u32 said = 0;
    if(said & 1 << kind) return;
    said |= 1 << kind;
    print("[mmx TRAP] ", what, "\n");
  }
  auto mxStop() -> void {
    if(mx.to) fclose(mx.to);
    if(mx.from) fclose(mx.from);
#if !defined(_WIN32)
    if(mx.pid > 0) { ::kill(mx.pid, SIGTERM); ::waitpid(mx.pid, nullptr, 0); }
#endif
    mx.to = mx.from = nullptr; mx.pid = 0;
  }
  auto mxStart() -> void {
    mxStop();
    mx.on = true; mx.front = 3; mx.wbuf = 0; mx.frames = 0; mx.frontFrame = 0;
#if defined(_WIN32)   //(the SNES runs as a child process over pipes: Linux / ares-headless only)
    print("[EverDrive PRO] mmx: the SNES process (MMX_REF) runs on Linux only - no pictures\n"); mx.dead = true; return;
#else
    const char* ref = getenv("MMX_REF");
    if(!ref) { print("[EverDrive PRO] mmx: MMX_REF is not set - the SNES does not run (no pictures)\n"); mx.dead = true; return; }
    //the ROM as the cart holds it: banks 16-19, the even byte a word's high half
    string rom = {Path::temporary(), "mmx_rom_", (u32)getpid(), ".sfc"};
    if(FILE* f = fopen(rom, "wb")) {
      for(u32 n : range(0x100000)) { n16 w = ram[16 << 18 | n]; fputc(w >> 8, f); fputc((u8)w, f); }
      fclose(f);
    }
    int a[2], b[2];
    if(::pipe(a) || ::pipe(b)) { mx.dead = true; return; }
    ::signal(SIGPIPE, SIG_IGN);
    int pid = ::fork();
    if(pid == 0) {
      dup2(a[0], 0); dup2(b[1], 1); close(a[1]); close(b[0]);
      if(mxSt4) setenv("ST_V2", "1", 1);
      execl(ref, ref, (const char*)rom, "--serve", (char*)nullptr);
      _exit(127);
    }
    close(a[0]); close(b[1]);
    mx.pid = pid; mx.to = fdopen(a[1], "wb"); mx.from = fdopen(b[0], "rb");
    print("[EverDrive PRO] mmx: the SNES started (", ref, ")\n");
#endif
  }
  auto mxRunFrame() -> void {               //one SNES frame: its picture to a buffer neither the newest nor the locked one
    if(!mx.to || mx.dead) return;
    if(mx.reset) { mx.frames = 0; mx.frontFrame = 0; mx.front = 3; }   //(the engine's counters start again, as its run going low)
    u8 p[6] = {(u8)mx.pad, (u8)(mx.pad >> 8), (u8)(mx.reset ? 1 : 0), (u8)(mx.pokes.size() / 4), mxBgMask, 0};
    mx.reset = false;
    u16* d = mxPic.data() + mx.wbuf * 57344; bool dropped = false;
    const u32 hn = mxSt4 ? 6 : 4;
    bool ok = fwrite(p, 1, hn, mx.to) == hn && (mx.pokes.empty() || fwrite(mx.pokes.data(), 1, mx.pokes.size(), mx.to) == mx.pokes.size());
    mx.pokes.clear();
    if(!ok || fflush(mx.to) || fread(d, 2, 57344, mx.from) != 57344) {
      print("[EverDrive PRO] mmx: the SNES process stopped\n"); mx.dead = true; return;
    }
    {   //(mx_ref --serve's tail: the song word, the frame's sound log)
      u16 h[2];
      if(fread(h, 2, 2, mx.from) != 2) { print("[EverDrive PRO] mmx: the SNES process stopped\n"); mx.dead = true; return; }
      mxMus = h[0];
      for(u32 k = mxQd; k < mxQ.size(); k++) { mxLog[mxLogWp] = mxQ[k]; mxLogWp = (mxLogWp + 1) & 511; }   //(the last frame's rest)
      mxQ.clear(); mxQd = 0;
      for(u32 k : range(h[1])) { u16 e; if(fread(&e, 2, 1, mx.from) != 1) break; mxQ.push_back((e & 0x0fff) | ((mx.frames & 15) << 12)); }
    }
    if(mxSt4) {   //(docs/24: VRAM, CGRAM, the registers; the tiles written this frame into the log)
      if(fread(mxVram.data(), 2, 32768, mx.from) != 32768 || fread(mxCg, 2, 256, mx.from) != 256 || fread(mxRegs, 2, 16, mx.from) != 16 || fread(&mxRing[mx.frames & 7][16], 2, 896, mx.from) != 896) {
        print("[EverDrive PRO] mmx: the SNES process stopped\n"); mx.dead = true; return;
      }
      u16 vn = 0; if(fread(&vn, 2, 1, mx.from) != 1) { mx.dead = true; return; }   //(the frame's VRAM writes as the engine logs them: a write's tile unless the entry before has it)
      for(u32 k : range(vn)) { u16 t; if(fread(&t, 2, 1, mx.from) != 1) { mx.dead = true; return; } mxDirty[(t >> 4) & 127] |= 1 << (t & 15); }
      ::memcpy(mxRing[mx.frames & 7], mxRegs, 32);
    }
    if(mxFit7) {   //(the engine's numbering: colours 1-255 in the order met, line by line; 0 the border; past 255: 255)
      static u16 tmp[57344]; ::memcpy(tmp, d, sizeof tmp); static u32 sums[224];
      //(fit 12: the table lives on - mxKnum, mxKn, mxKovf - and is started again at a picture's end unless kept and not full)
      std::vector<u16>& num = mxKnum; u32& n = mxKn; bool& ovf = mxKovf;
      ::memset(d, 0, 57344 * 2);
      for(u32 y : range(224)) {
        u32 hs = 0;
        for(u32 x : range(256)) {
          u32 i = y * 256 + x;
          u16 c = tmp[i] & (mxCoarse ? 0x7bde : 0x7fff); u16 k = num[c];
          if(!k) { if(n <= 255 && !ovf) { k = n; num[c] = k; mxKpal[n] = c; if(++n == 256) ovf = true; } else k = 255; }
          d[i >> 1] |= i & 1 ? k : k << 8;
          hs = (hs << 1 | hs >> 31) + c;
        }
        if(mxSt3) { sums[y] = hs; }
      }
      for(u32 k = 1; k < n; k++) d[0x7000 + k] = mxKpal[k];   //(the whole palette with each picture)
      d[0x7100] = (mxSt3 ? (mxGen & 127) << 9 : 0) | (ovf ? 0x100 : 0) | (n & 0xff);
      if(mxSt4) d[0x71f0] = mxBgMask;   //(docs/24: the layers this picture was drawn with, + 0xE3E0)
      dropped = mxSt3 && mxKeep && ovf && !mxFresh;
      if(!mxKeep || ovf || !mxSt3) { std::fill(num.begin(), num.end(), 0); n = 1; ovf = false; mxGen++; mxFresh = true; } else mxFresh = false;
      if(mxFit9) {   //(the engine's runs: line y's table entry 0x100 + the words before it; 32 border pixels, its runs of at most
                     // 256, 32 border pixels; past 0x6D00 words the count's bit 15 and no more words)
        u32 rw = 0; bool rov = false;
        auto put = [&](u16 w) { if(rov) return; d[0x7300 + rw] = w; if(++rw == 0x6d00) rov = true; };
        for(u32 y : range(224)) {
          d[0x7200 + y] = 0x100 + rw; put(0x1f00);
          u8 rc = 0; u32 rl = 0;
          for(u32 x : range(256)) {
            u16 w = d[(y * 256 + x) >> 1]; u8 k = x & 1 ? w & 0xff : w >> 8;
            if(x == 0) { rc = k; rl = 0; }
            else if(k == rc && rl != 255) rl++;
            else { put(rl << 8 | rc); rc = k; rl = 0; }
          }
          put(rl << 8 | rc); put(0x1f00);
        }
        d[0x7101] = (rov ? 0x8000 : 0) | rw;
      }
      if(mxSt3) for(u32 y : range(224)) { d[0x7102 + y] = (u16)sums[y]; mxSumHi[mx.wbuf][y] = (u16)(sums[y] >> 16); }   //(the high halves: + 0x1C000 + 2y)
    }
    mx.frames++;
    if(mxSt3 && getenv("ARES_ST3_LOG")) {   //(a line every 300 frames: the keep bit, the pictures dropped, the table's starts, the colours)
      static u32 drops, kept; if(dropped) drops++; if(mxKeep) kept++;
      if(mx.frames % 300 == 0) { print("[st3] frame ", mx.frames, ": keep on in ", kept, " of 300, dropped ", drops, ", table starts ", mxGen, ", numbers used ", mxKn - 1, "\n"); drops = 0; kept = 0; }
    }
    if(dropped) return;   //(fit 12: a picture that filled a kept table is not shown)
    mx.frontFrame = mx.frames; mx.front = mx.wbuf;
    for(u32 k : range(3)) if(k != mx.front && k != mx.lock) { mx.wbuf = k; break; }
  }
  auto mxRead(u32 off, n16& value) -> bool {
    if(!mx.armed) return false;
    if(mxSt3 && off >= 0x1c000 && off < 0x1c1c0) { value = mxSumHi[mx.lock == 3 ? 2 : mx.lock][(off - 0x1c000) >> 1]; return true; }
    if(off < 0x1c000) {
      if(mx.lock == 3 && mx.on) mxTrap(1, "a picture read with no picture locked (the cart answers from picture 2)");
      value = mxPic[(mx.lock == 3 ? 2 : mx.lock) * 57344 + (off >> 1)];
      return true;
    }
    if(off >= 0x40000 && off < 0x40100) {
      dxSync();
      if(off >> 1 == 0x40080 >> 1 && !mx.on) mxStart();
      u32 k = off >> 1 & 7;
      value = (n16)(k == 0 ? (u32)mx.frontFrame : k == 1 ? mx.front : k == 2 ? (u32)mx.frames : k == 3 ? mxLogWp : k == 4 ? 0x4d58u : k == 6 && mxSt4 ? 0x530du : k == 6 && mxSt3 ? 0x530cu : k == 6 && mxSt2 ? 0x530bu : k == 6 && mxFit9 ? 0x0609u : k == 6 && mxFit8 ? 0x0608u
                    : k == 6 && mxFit7 ? 0x0607u : k == 6 && mxFit6 ? 0x0606u : k == 7 && mxFit8 ? (u32)mxMus : 0u);
      return true;
    }
    if(mxFit6 && off >= 0x40200 && off < 0x40300) {   //(fit 6) run / hold / reset
      dxSync();
      if(mx.on && mxSt2 && (off >> 1 & 7) >= 4) { u32 k = off >> 1 & 7; if(k == 4) mxCoarse = true; if(k == 5) mxCoarse = false; if(mxSt3 && k == 6) mxKeep = true; if(mxSt3 && k == 7) mxKeep = false; return false; }
      if(mx.on) { u32 k = off >> 1 & 3; if(k == 0) mx.hold = false; if(k == 1) mx.hold = true; if(k == 2) { mx.reset = true; mx.frames = 0; mx.frontFrame = 0; mx.front = 3; mxMus = 0; mxLogWp = 0; mxQ.clear(); mxQd = 0; } }   //(the engine's counters at once, as its run going low)
      return false;
    }
    if(mxFit6 && off >= 0x44000 && off < 0x48000) { mx.pokeA = off >> 1 & 0x1fff; return false; }
    if(mxFit6 && off >= 0x4d000 && off < 0x4d200) {
      if(mx.on && mx.pokes.size() < 4 * 255) { u8 q[4] = {(u8)mx.pokeA, (u8)(mx.pokeA >> 8), (u8)(off >> 1), 0}; mx.pokes.insert(mx.pokes.end(), q, q + 4); }
      return false;
    }
    if(off >= 0x40100 && off < 0x40200) { dxSync(); mx.lock = off >> 1 & 3; return false; }
    if(mxSt4) {
      if(off >= 0x20000 && off < 0x30000) { value = mxVram[(off - 0x20000) >> 1]; return true; }
      if(off >= 0x4a000 && off < 0x4a200) { value = mxCg[(off >> 1) & 255]; return true; }
      if(off >= 0x4a200 && off < 0x4a220) { value = mxRegs[(off >> 1) & 15]; return true; }
      if(off >= 0x4c000 && off < 0x4c100) { value = mxDirty[(off >> 1) & 127]; mxDirty[(off >> 1) & 127] = 0; return true; }   //(read and cleared)
      if(off >= 0x50000 && off < 0x54000 && (off & 0x7ff) < 912 * 2) { value = mxRing[(off >> 11) & 7][(off & 0x7ff) >> 1]; return true; }
      if(off >= 0x40400 && off < 0x40440) { mxBgMask = off >> 1 & 0x1f; return false; }
    }
    if(off >= 0x60000 && off < 0x68000) {
      if(mx.on) {
        u16 np = off >> 1 & 0xfff;
        static int padlog = -1; if(padlog < 0) padlog = getenv("ARES_MX_PADLOG") ? 1 : 0;   //(each change of the SNES pad, with the SNES frame)
        if(padlog && np != mx.pad) print("[mx pad] frame ", mx.frames, ": ", hex(mx.pad, 3L), " -> ", hex(np, 3L), "\n");
        mx.pad = np;
      }
      return false;
    }
    if(off >= 0x4e000 && off < 0x4e400) { value = mxLog[off >> 1 & 511]; return true; }
    return false;
  }
  auto mxWrite(u32 off, n16 data) -> void {
    if(off < 0x41000 || off >= 0x41400) return;
    if(!(off & 2)) mx.cfgHi = data;
    else if((off >> 2 & 0xff) == 0xff) {
      mx.armed = (mx.cfgHi << 16 | data) == 0x4d584f4e;
      if(mx.armed && !mx.said) { mx.said = true; print("[EverDrive PRO] mmx: the key - the window is the core's\n"); }
    }
  }

  //Tomba CD32X's engine (MicroNut99/Tomba_CD32X fpga/tomba_core.sv; docs/02): the 'tomba' configuration (build 10's
  //.rbf by its SHA-256 above, or a mega-pro.rbf.ares naming it) - a PS1 drawing machine beside krikzz's map_ssf: the
  //GTE, the game's model drawing loops, DrawOTag and the GPU, drawing into two 8-bit pictures in the cart's SRAM that
  //the SH2 copies out through a window. krikzz's mapper until the key; then SH2 reads of cart 0x3E0000-0x3FFFFF are
  //the engine's, answered by its model (board/tomba/tomba.c: bit for bit what the Verilog does in Tomba's
  //tools/m1/rtl/tb_core.cpp SHADOW=1 - frames, 1,290 model draws, uploads: every memory word and read the same).
  //Its time: each command word keeps the engine busy for the model's estimate (tomba_t est, 50 MHz clocks, within
  //2.5 % of the Verilog on the measured frames) x TOMBA_SPEED percent (100 by default), and the words sent meanwhile
  //wait in the cart's queue (1,024 words, FULL from 768). The engine reads and writes the cart's PSRAM (the PS1 RAM's
  //pages, VRAM from word 0x600000) - here the cart's 16 MB itself. Traps ("[tomba TRAP]"): words lost to a full queue;
  //a walk past 1,000,000 nodes (an ordering table that never ends: the cart would never be idle); an MVMVA form the
  //cart does not do as the PS1 (its matrix not RT, its vector not TR or V0/IR). TOMBA_TRACE=1 prints each DrawOTag
  //and model draw. Its SRAM starts with a pattern, as the cart's starts with garbage. A green run here is never a
  //console pass.
  bool tbOn = false;
  bool tbW3 = false;             //build 11 ('tomba11'): window 3's bank from the SH2 (docs/09)
  //build 12 ('tomba12', Tomba_CD32X docs/15-16): the PS1's CPU in the engine (board/tomba/tmips.c, fpga/tmips.sv's
  //instructions and clocks: in lockstep with Mednafen on 6,954,182 of the game's instructions through this model's
  //command port, tools/cpu/tb_model.c). It runs to the time of each console access to the cart (tbCpu): nothing else
  //sees it. The queue keeps its order; a word waits only for what the cart's would wait for - a GP0 word and DrawOTag
  //for the drawing (tbBusy), any word for a ClearOTagR or a PS1 RAM word before it (tbCsBusy). Traps: a register
  //written or the CPU set going while it runs (the cart ignores it). TOMBA_CPUTRACE=1: each stop, why and where.
  bool tbB12 = false;
  u64 tbCpuAt = 0;               //the CPU has run to this time (cfxNow(): nanoseconds)
  u64 tbFlushEnd = 0;            //(build 12) the CPU empties its instruction cache until this time: not stopped, deaf
  u64 tbCsBusy = 0;              //(build 12) a command still running (ClearOTagR, a PS1 RAM word) until this time
  u64 tbStops = 0;
  u64 tbStopAt = 0;
  auto tbTrace() -> bool {   //TOMBA_CPUTRACE=1 (or =<seconds>: from then on)
    static s64 from = [] { auto e = getenv("TOMBA_CPUTRACE"); return e ? (s64)atoi(e) : (s64)-1; }();
    return from >= 0 && (from <= 1 || cfxNow() >= (u64)from * 1'000'000'000);
  }
  u64 tbRunClk = 0, tbStatAt = 0, tbStatStops = 0;   //(TOMBA_CPUSTAT)
  bool tbW3On = false;
  n5 tbW3Bank = 3;
  tomba_t tb = {};
  std::vector<uint16_t> tbSram;
  u16 tbQ[1024] = {};
  u64 tbQt[1024] = {};           //(build 12) when each queued word came
  u32 tbQr = 0, tbQn = 0;
  u64 tbBusy = 0;                //busy until this time (cfxNow(): nanoseconds)
  bool tbSaid = false;
  u32 tbErrSaid = 0;
  auto tbTrap(u32 kind, const string& what) -> void { coreTrap(TrapTomba, kind, what); }
  static auto tbPsramRd(void* ctx, uint32_t w) -> uint16_t { return (u16)((EverDrivePro*)ctx)->ram[w & 0x7fffff]; }
  static auto tbPsramWr(void* ctx, uint32_t w, uint16_t v) -> void { ((EverDrivePro*)ctx)->ram[w & 0x7fffff] = v; }
  static auto tbPercent() -> u64 {
    static u64 p = [] { auto e = getenv("TOMBA_SPEED"); return e && atoi(e) > 0 ? (u64)atoi(e) : (u64)100; }();
    return p;
  }
  auto tbReset() -> void {
    tb.psram_rd = &EverDrivePro::tbPsramRd; tb.psram_wr = &EverDrivePro::tbPsramWr; tb.sram = tbSram.data(); tb.ctx = this;
    tomba_reset(&tb, TB_KEY1, tbB12 ? TB_ID12 : tbW3 ? 0xC5 : TB_ID);
    tb.gte_lag = rbfModel == "tomba12";
    tbQr = tbQn = 0; tbBusy = 0; tbSaid = false; tbErrSaid = 0; tbCpuAt = 0; tbCsBusy = 0; tbFlushEnd = 0; tbStops = 0;
    if(tbW3On) invalidate(3 << 19, 0x80000);
    tbW3On = false; tbW3Bank = 3;
  }
  //(build 12) the CPU to time t
  auto tbCpu(u64 t) -> void {
    if(!tbB12 || !tb.on) return;
    if(tb.cpu.stop) { if(t > tbCpuAt) tbCpuAt = t; return; }
    if(t <= tbCpuAt + 20) return;
    s64 clocks = (s64)((t - tbCpuAt) / 20), spent = tomba_cpu_run(&tb, clocks);
    tbRunClk += (u64)spent;
    if(getenv("TOMBA_CPUSTAT") && t >= tbStatAt + 1'000'000'000) {   //(each second: the CPU's share of it running, its stops)
      if(tbStatAt) print("[tomba] the CPU ran ", tbRunClk * 100 / 50'000'000, "% of the last second, ", tbStops - tbStatStops, " stops\n");
      tbStatAt = t; tbRunClk = 0; tbStatStops = tbStops;
    }
    tbCpuAt += (u64)(tb.cpu.stop ? spent : clocks) * 20;
    if(tb.err & ~tbErrSaid & 2) { tbTrap(2, {"the CPU's MVMVA ", hex(tb.err_ins, 8L), " (matrix ", (tb.err_ins >> 17) & 3, ", vector ", (tb.err_ins >> 15) & 3,
      ", translation ", (tb.err_ins >> 13) & 3, "): the cart's tgeo does it as RT x V0 + TR - not as the PS1"}); tbErrSaid |= 2; }
    if(tb.cpu.stop) {
      tbStops++;
      tbStopAt = tbCpuAt;
      if(tbTrace()) print("[tomba] the CPU stopped (why ", tb.cpu.why, ") at ", hex(tb.cpu.h_pc, 8L), " word ", hex(tb.cpu.h_ir, 8L),
        " ea ", hex(tb.cpu.h_ea, 8L), ", ", tbCpuAt / 1000, " us\n");
    }
  }
  //a word into the engine at the time it takes it; it is busy for the word's estimate from then
  auto tbFeed(u16 w, u64 start) -> void {
    if(tbB12) {
      tbCpu(start);
      bool was = tb.cpu.stop; u32 o = w & 0x7f;
      if((w & 0x6000) == 0x4000 && !was && (o == 18 || (o == 19 && ((w >> 7) & 7) != 2 && ((w >> 7) & 7) < 4)))
        tbTrap(3, {"op ", o, " (index ", (w >> 7) & 63, ") while the CPU runs: the cart ignores it - stop it first (op 19 index 2) and wait for status bit 3"});
      //(tmips.sv S_FL: op 19 index 3 clears a tag a clock, 1,024 clocks; until it is back in S_H the status says "not
      // stopped" and a register write, a go or another flush is lost)
      if((w & 0x6000) == 0x4000 && start < tbFlushEnd && (o == 18 || (o == 19 && ((w >> 7) & 7) != 2 && ((w >> 7) & 7) < 4))) {
        tbTrap(4, {"op ", o, " (index ", (w >> 7) & 63, ") while the CPU empties its instruction cache (20 us after op 19 index 3): the cart loses it - wait for status bit 3 after the flush"});
        return;
      }
      if((w & 0x6000) == 0x4000 && o == 19 && ((w >> 7) & 7) == 3 && was) tbFlushEnd = start + 1026 * 20;
      tomba_word(&tb, w);
      if(tb.err & 4) { tb.err &= ~4; tbTrap(5, {"the CPU's register ", tb.err_ins, " read or written (op ", o, ") with a load into it in flight (a halt's stop: the load lands at the next instruction's decode) - the read is the old value, a write is lost; run one instruction first"}); }
      if(was && !tb.cpu.stop) { tbCpuAt = start; if(tbTrace()) print("[tomba]   on after ", (start - tbStopAt) / 1000, " us\n"); }
      u64 clocks = tb.est * tbPercent() / 100;
      if(tomba_waits(w)) tbBusy = start + clocks * 20;
      else if((w & 0x6000) == 0x4000 && (o == 12 || o == 20 || o == 21)) tbCsBusy = start + clocks * 20;
      if(getenv("TOMBA_TRACE") && (w & 0x607f) == 0x400d)
        print("[tomba] DrawOTag: ", tb.nodes, " nodes, ", clocks / 50, " us from ", start / 1000, " us\n");
      if(tb.err & ~tbErrSaid & 1) tbTrap(1, {"a DrawOTag walked past 1,000,000 nodes: an ordering table that never ends (bit 23 of a link) - the cart would stay busy for ever"});
      if(tb.err & ~tbErrSaid & 2) tbTrap(2, {"an MVMVA the cart does not do as the PS1: its matrix is RT only, its vector TR only, V1 / V2 read as V0 (tgeo.sv)"});
      tbErrSaid |= tb.err; tb.err = 0;
      return;
    }
    tomba_word(&tb, w);
    u64 clocks = tb.est * tbPercent() / 100;
    tbBusy = start + clocks * 20;   //(50 MHz)
    if(getenv("TOMBA_TRACE") && ((w & 0x607f) == 0x400d || (w & 0x607f) == 0x400b))
      print("[tomba] ", (w & 0x7f) == 13 ? string{"DrawOTag: "} : string{"model draw: "}, (w & 0x7f) == 13 ? string{tb.nodes, " nodes, "} : string{},
        clocks / 50, " us from ", start / 1000, " us\n");
    if(tb.err & ~tbErrSaid & 1) tbTrap(1, {"a DrawOTag walked past 1,000,000 nodes: an ordering table that never ends (bit 23 of a link) - the cart would stay busy for ever"});
    if(tb.err & ~tbErrSaid & 2) tbTrap(2, {"an MVMVA the cart does not do as the PS1: its matrix is RT only, its vector TR only, V1 / V2 read as V0 (tgeo.sv)"});
    tbErrSaid |= tb.err; tb.err = 0;
  }
  auto tbDrain(u64 now) -> void {
    if(tbB12) {   //(in order; a word waits only for what it needs)
      while(tbQn) {
        u16 w = tbQ[tbQr];
        u64 at = max(max(tbCsBusy, tbQt[tbQr]), tomba_waits(w) ? tbBusy : (u64)0);
        if(at > now) break;
        tbQr = (tbQr + 1) & 1023; tbQn--;
        tbFeed(w, at);
      }
      return;
    }
    while(tbQn && tbBusy <= now) {
      u16 w = tbQ[tbQr]; tbQr = (tbQr + 1) & 1023; tbQn--;
      tbFeed(w, tbBusy);
    }
  }
  //an SH2 read of cart 0x3E0000-0x3FFFFF: true when the engine answers it
  auto tbRead(u32 a, n16& value) -> bool {
    a &= 0x3ffffe;
    uint16_t v;
    if(!tb.on) {   //off: the mapper answers; the engine watches for its key
      if(!tomba_read(&tb, a, &v)) return false;
      tbQr = tbQn = 0; tbBusy = 0;
      if(!tbSaid) { tbSaid = true; print("[EverDrive PRO] tomba: the key - the engine is on (ID ", hex(tb.id, 2L), ")\n"); }
      value = v; return true;
    }
    u64 now = cfxNow();
    tbDrain(now);
    tbCpu(now);
    if(a < TB_CMD_BASE) { tomba_read(&tb, a, &v); value = v; return true; }   //the shown picture's window
    u16 w = (a - TB_CMD_BASE) >> 1;
    if(tbB12 && tomba_queued(w)) {
      if(!tbQn && tbCsBusy <= now && (!tomba_waits(w) || tbBusy <= now)) tbFeed(w, now);
      else if(tbQn == 1024) { tb.lost++; tbTrap(0, {"a word lost: the cart's queue was full (1,024 words) - wait while the status says FULL (bit 1)"}); }
      else { tbQ[(tbQr + tbQn) & 1023] = w; tbQt[(tbQr + tbQn) & 1023] = now; tbQn++; }
    } else if(tbB12 && w == 4) {   //(build 12's diagnostic word 4: the queue, a command running, the CPU stopped, the walk)
      tomba_read(&tb, a, &v);
      if(now < tbFlushEnd) v &= ~0x1000;
      value = (u16)(v | (tbQn ? 1 : 0) | (tbCsBusy > now ? 2 : 0) | (tbBusy > now ? 0x8000 : 0));
      return true;
    } else if(tomba_queued(w)) {
      if(!tbQn && tbBusy <= now) tbFeed(w, now);
      else if(tbQn == 1024) { tb.lost++; tbTrap(0, {"a word lost: the cart's queue was full (1,024 words) - wait while the status says FULL (bit 1)"}); }
      else { tbQ[(tbQr + tbQn) & 1023] = w; tbQn++; }
    } else if(w >= 1 && w < 16) { tomba_read(&tb, a, &v); value = v; return true; }   //the latch, the counters
    else if(tbW3 && w >= 0x1000 && w < 0x1040) {   //(build 11: window 3's bank, at once)
      bool on = !(w & 0x20); n5 b = w & 31;
      if(on != tbW3On || (on && b != tbW3Bank)) { tbW3On = on; tbW3Bank = b; invalidate(3 << 19, 0x80000); }
    }
    v = tomba_status(&tb);
    if(tbB12 && now < tbFlushEnd) v &= ~8;   //(not stopped while it flushes)
    if(tbQn || tbBusy > now || (tbB12 && tbCsBusy > now)) v |= TB_ST_BUSY;
    if(tbQn >= 768) v |= TB_ST_FULL;
    value = v;
    return true;
  }

  //the cart geometry engine (see JfGeo above)
  boolean geoOn;
  u16 geoParam[JFGEO_NPARAM] = {};
  u32 geoIndex = 0;
  u8 geoRam[0x40000] = {};       //the engine's SRAM as the window shows it: buffer 0 at 0, buffer 1 at 0x20000
  u64 geoBusy = 0;               //Thread::clock units of engine time left
  u64 geoLast = 0;               //the clock at the last access (the scheduler lowers all clocks now and then,
                                 //so the time is counted in steps between accesses, a step back = none)
  u8 geoFrames = 0;
  static auto geoRead(void* ctx, u32 a) -> u16 {
    auto self = (EverDrivePro*)ctx;
    return self->ram[(a >> 1) & 0x7fffff];
  }
  auto geoNow() -> u64 {
    if(!cpu.active()) return m32x.shm.active() ? m32x.shm.clock() : m32x.shs.clock();
    return cpu.clock();
  }
  auto geoTick() -> void {
    u64 now = geoNow();
    if(now > geoLast) { u64 d = now - geoLast; geoBusy = geoBusy > d ? geoBusy - d : 0; }
    geoLast = now;
  }
  auto geoStatus() -> n16 {
    return (geoBusy ? 1 : 0) | geoFrames << 8;
  }
  auto geoAccess(u32 local) -> n16 {
    geoTick();
    if(local < 0x1c0000) {
      u32 a = local - 0x180000;
      return geoRam[a] << 8 | geoRam[a + 1];
    }
    if(local < 0x1e0000) {
      if(geoIndex < JFGEO_NPARAM) geoParam[geoIndex++] = (local - 0x1c0000) >> 1;
      return geoStatus();
    }
    if(local == 0x1e0000) { geoIndex = 0; return geoStatus(); }
    if(local == 0x1e0002) {
      JfGeo::JfGeoStats st;
      u8* out = geoRam + (geoParam[15] & 1) * 0x20000;
      JfGeo::jfgeo_frame(geoRead, this, geoParam, out, &st);
      u64 clocks = (u64)st.mem_reads * 12 + (u64)st.mem_writes * 6 + (u64)st.vertices * 40 + (u64)st.triangles * 8;
      geoBusy = (u64)((u128)Thread::Second * clocks / 50'000'000);
      geoFrames++;
      if(auto v = getenv("ARES_JFGEO_LOG"); v && v[0] == '1')
        print("jfgeo: frame ", geoFrames, " objects ", st.drawn_objects, " vertices ", st.vertices,
              " written ", st.written, " clocks ", clocks, "\n");
      return geoStatus();
    }
    return geoStatus();
  }

  auto load() -> void override {
    x7 = pak->attribute("everdriveModel") == "x7";
    sd.choose(x7 ? "x7" : "pro", pak->attribute("sdcard").data());
    if(sd.kind == "medpro" && !sd.path.empty()) edio.sdRoot = sd.path;   //(the MCU's card: a folder)
    if(sd.kind == "x7") sd.x7.load(sd.path);
    if(x7 || sd.kind != "medpro") print("[EverDrive", x7 ? " X7" : " PRO", "] SD card controller: ", sd.kind.c_str(), sd.path.empty() ? "" : " - ", sd.path.c_str(), "\n");
    identifyRbf();
    cfxOn = rbfModel.beginsWith("cartfx-");
    if(cfxOn) {
      cfxSram.resize(0x40000);
      for(u32 n : range(0x40000)) cfxSram[n] = (u16)(n * 0x9e37 + 0x5a5a);
      cfxReset();
    }
    dvOn = rbfModel == "dvfx" || rbfModel == "dvfx2" || rbfModel == "dvfx3" || rbfModel == "dvfx4" || rbfModel == "dvfx5";
    if(dvOn) dvReset();
    dsOn = rbfModel == "dvfx2" || rbfModel == "dvfx3" || rbfModel == "dvfx4" || rbfModel == "dvfx5";
    dsKit3 = rbfModel == "dvfx3" || rbfModel == "dvfx4" || rbfModel == "dvfx5";
    ltOn = rbfModel == "dvfx4" || rbfModel == "dvfx5";
    stOn = rbfModel == "dvfx5";
    lt = {};
    if(dsOn) {
      if(!ds) ds = new dvsfx_t;
      dvsfx_reset(ds);
      dsBank.assign(0x400000, 0);
      dsStream = cartridge->node->append<Node::Audio::Stream>("DVFX SFX");
      dsStream->setChannels(2);
      dsStream->setFrequency(44100);
      print("[EverDrive PRO] ", rbfModel, ": DevilutionCD32X FX's sound core (the model", dsKit3 ? ", kit 3: the music stream" : ", as kit 2", ") beside the renderer\n");
    }
    edio.ctx = this; edio.bulk = &EverDrivePro::edioBulk; edio.fetch = &EverDrivePro::edioFetch; edio.nowUs = &EverDrivePro::edioNow;
    dmOn = rbfModel == "doomsfx";
    if(dmOn) {
      if(!dm) dm = new sfx_t;
      dmRing.assign(0x40000, 0);
      dm->ring = dmRing.data();
      sfx_reset(dm);
      dmBank.assign(0x400000, 0);
      dmStream = cartridge->node->append<Node::Audio::Stream>("DOOM SFX");
      dmStream->setChannels(2);
      dmStream->setFrequency(44100);
      print("[EverDrive PRO] doomsfx: DOOM CD32X's sound core (the model)\n");
    }
    dracx = rbfModel == "dracx";
    rrfx = rbfModel == "rrfx";
    orfx = rbfModel == "orfx" || rbfModel == "orfx15" || rbfModel == "orfx16";
    if((rbfModel == "orfx15" || rbfModel == "orfx16") && !getenv("ARES_ORFX_KIT")) fx.t.kit = rbfModel == "orfx16" ? 16 : 15;
    if(orfx && fx.t.kit >= 15) {   //(kit 15: the FM effects through the cart's sound)
      oxStream = cartridge->node->append<Node::Audio::Stream>("OutRun effects");
      oxStream->setChannels(2);
      oxStream->setFrequency(44100);
    }
    ordbg = rbfModel == "ordbg" || orfx;
    gotx = rbfModel == "gotx";
    sapx = rbfModel == "sapx";
    shfx = rbfModel == "shfx";
    m92fx = rbfModel == "m92";
    if(m92fx) { mf.wordFn = [](void* c, u32 w) -> u16 { return (u16)((EverDrivePro*)c)->ram[w & 0x7fffff]; }; mf.wordCtx = this; }
    tbOn = rbfModel == "tomba" || rbfModel == "tomba11" || rbfModel == "tomba12" || rbfModel == "tomba12b";
    mxOn = rbfModel == "mmx" || rbfModel == "mmx5" || rbfModel == "mmx7" || rbfModel == "mmx8" || rbfModel == "mmx9" || rbfModel == "st2" || rbfModel == "st3" || rbfModel == "st4";
    mxFit6 = rbfModel == "mmx" || rbfModel == "mmx7" || rbfModel == "mmx8" || rbfModel == "mmx9" || rbfModel == "st2" || rbfModel == "st3" || rbfModel == "st4";
    mxFit7 = rbfModel == "mmx7" || rbfModel == "mmx8" || rbfModel == "mmx9" || rbfModel == "st2" || rbfModel == "st3" || rbfModel == "st4";
    mxFit8 = rbfModel == "mmx8" || rbfModel == "mmx9" || rbfModel == "st2" || rbfModel == "st3" || rbfModel == "st4";
    mxFit9 = rbfModel == "mmx9" || rbfModel == "st2" || rbfModel == "st3" || rbfModel == "st4";
    mxSt4 = rbfModel == "st4"; mxBgMask = 0x1f;
    mxSt3 = rbfModel == "st3" || mxSt4;   //(fit 12: the fit word 0x530C; a line's 32-bit sum at + 0xE204 + 2y / + 0x1BE00 + 2y, the keep bit + 0x4020C on /
                                 // + 0x4020E off, + 0xE200 = {the table's starts, past 255, the next number}, the runs' room 0x6C00 words)
    mxKeep = false; mxGen = 0; mxFresh = true; mxKn = 1; mxKovf = false; std::fill(mxKnum.begin(), mxKnum.end(), 0);
    mxSt2 = rbfModel == "st2" || rbfModel == "st3" || rbfModel == "st4";   //(Super Turrican 2 32X MD+FX fit 11: fit word 0x530B, the coarse-colour bit at + 0x40208 on / + 0x4020A off)
    mxCoarse = false;   //(fit 5, 'mmx5': no hold, reset or poke; register word 6 is its held-tick count)
    if(mxOn) mxPic.assign(3 * 57344, 0);
    tbW3 = rbfModel == "tomba11";
    tbB12 = rbfModel == "tomba12" || rbfModel == "tomba12b";
    if(tbOn) {
      tbSram.resize(0x40000);
      for(u32 n : range(0x40000)) tbSram[n] = (u16)(n * 0x9e37 + 0x5a5a);
      tbReset();
    }
    neo.reset();
    if(rbfModel == "neo68k") {
      neo = std::make_unique<Neo68k>(*this);
      for(auto& kv : nall::split(rbfParams, " ")) {
        if(kv == "packed") { neo->packed = true; continue; }
        auto p = nall::split(kv, "=");
        if(p.size() != 2) continue;
        u32 v = p[1].beginsWith("0x") ? (u32)p[1].slice(2).hex() : (u32)p[1].natural();
        if(p[0] == "rom") { neo->romOff = v; continue; }
        if(p[0] == "table") { neo->tableOff = v; continue; }
        if(p[0] == "spill") { neo->spillOff = v; continue; }
        if(p[0] == "boot" && v >= 32) { neo->bootOff = v; continue; }
        if(p[0] == "window" && v >= 32) { neo->windowAddr = v; neo->protocol = 3; continue; }
        if(v > 30) { print("[EverDrive PRO] neo68k: bank ", v, " for ", p[0], " refused (banks 0-30; never 31)\n"); continue; }
        if(p[0] == "prog") neo->progBank = v;
        if(p[0] == "bios") neo->biosBank = v;
        if(p[0] == "boot") neo->bootBank = v;
        if(p[0] == "window") neo->window = v;
      }
      if(neo->packed) print("[EverDrive PRO] neo68k: the packed program ROM at ", hex(neo->romOff), ", its table at ", hex(neo->tableOff),
            ", the spill at ", hex(neo->spillOff), ", the boot block at ", hex(neo->bootOff), "\n");
      else print("[EverDrive PRO] neo68k: program bank ", neo->progBank, ", BIOS bank ", neo->biosBank, ", boot bank ", neo->bootBank, "\n");
      if(neo->windowAddr) print("[EverDrive PRO] neo68k: the SH2s' window at cart ", hex(neo->windowAddr), "-", hex(neo->windowAddr + 0x37fff), " (protocol 3)\n");
      else print("[EverDrive PRO] neo68k: the SH2s' window: bank ", neo->window, "\n");
    }
    ram.allocate(16_MiB >> 1, 0xffff);
    //the EverDrive's RAM is not blank: it keeps whatever was there (other games, the menu).  A fixed
    //pattern instead of 0xffff, so a program that reads memory it never wrote shows it at once (an AND
    //with 0xffff hid the cartridge boot's Word RAM bug, 25 Oct 2026)
    for(u32 address : range(ram.size())) ram.write(address, (n16)(address * 0x9e37 + 0x5a5a));
    rayPresent = getenv("ARES_RAYFX") && getenv("ARES_RAYFX")[0] == '1';
    ray.cart = &EverDrivePro::rayCart; ray.ctx = this;
    rfx_reset(&ray);
    ramCart = pak->attribute("ramcart").boolean();
    //Jumping Flash's engine: on when the mega-pro.rbf beside the launcher is its core (a "jfgeo" sidecar,
    //fpga/jfgeo/quartus/build_jfgeo.bat writes it), as on the console; ARES_JFGEO=1 / 0 forces it on / off
    geoOn = rbfModel == "jfgeo";
    if(auto v = getenv("ARES_JFGEO"); v && v[0]) geoOn = v[0] == '1';
    if(geoOn) print("[EverDrive PRO] Jumping Flash cart geometry engine (jfgeo) in window 3\n");
    cdBoot  = ramCart && !pak->attribute("bootable").boolean();
    writeProtect = pak->attribute("writeProtect").boolean();

    if(ramCart) {
      if(auto fp = pak->read("ram.cart")) {
        u32 words = min((u32)(fp->size() >> 1), ram.size());
        for(u32 address : range(words)) ram.write(address, fp->readm(2L));
      }
    }

    mdp.load(cartridge->node, x7 ? string{} : pak->attribute("mdpCue"));   //(a .cue beside the game: the EverDrive's OS turns MD+ on; not the X7)
    if(x7 && ramCart) {   //(the X7: bank 31's upper 256 KB loses its odd bytes at a power-off - console, x7probe run 7A08)
      u32 seed = 0x7a08;
      for(u32 w = (SaveBank << 18) + 0x20000; w < (SaveBank + 1) << 18; w++) {
        seed = seed * 1103515245 + 12345;
        n16 v = ram[w]; v.byte(0) = (u8)(seed >> 16); ram.write(w, v);
      }
    }
    program.clear();
    if(auto fp = pak->read("program.rom")) {
      program.resize(min((u32)fp->size(), (u32)16_MiB));
      fp->read({program.data(), program.size()});
      if(ramCart) wipePSRAM();  //a launcher: the EverDrive menu ran before it
      putProgram();
    }

    if(!ramCart) {
      if(auto fp = pak->read("save.ram")) {
        u32 words = min((u32)(fp->size() >> 1), 0x40000u);
        for(u32 address : range(words)) ram.write(SaveBank << 18 | address, fp->readm(2L));
      }
    }
  }

  auto save() -> void override {
    if(ramCart) {
      if(auto fp = pak->write("ram.cart")) {
        fp->seek(0);
        u32 words = min((u32)(fp->size() >> 1), ram.size());
        for(u32 address : range(words)) fp->writem(ram[address], 2L);
      }
    } else if(auto fp = pak->write("save.ram")) {
      fp->seek(0);
      u32 words = min((u32)(fp->size() >> 1), 0x40000u);
      for(u32 address : range(words)) fp->writem(ram[SaveBank << 18 | address], 2L);
    }
  }

  auto answersDuringRV() -> bool override { return true; }  //garbage, not held off (see the top)
  auto sh2Window(n24 address) -> bool override {
    if(!m92fx || !mf.on) return false;
    u32 o = offset(address);
    return (o >> 19) == M92Fx::Bank && (o & 0x7ffff) < 0x40000;   //(the picture: the registers answer at a cart read's pace)
  }

  //the EverDrive menu wipes the PSRAM (banks 0-29) before it starts a ROM (see the top): the pattern
  auto wipePSRAM() -> void {
    for(u32 address : range(30u << 18)) ram.write(address, (n16)(address * 0x9e37 + 0x5a5a));
  }

  //the ROM into the start of the memory, as the EverDrive loads a game from its SD card
  auto putProgram() -> void {
    for(u32 address = 0; address + 1 < program.size(); address += 2) {
      ram.write(address >> 1, program[address] << 8 | program[address + 1]);
    }
  }

  //A1-A21: the cart sees the same 4 MB whether it is reached at 0x000000 (cartridge boot),
  //0x400000 (a Mega CD booted its disc) or through the 32X (0x880000, 0x900000, the SH2's 0x02000000)
  auto offset(n24 address) const -> u32 {
    n22 local = address;
    if(tbW3On && (local >> 19) == 3) return (u32)tbW3Bank << 19 | (u32)(n19)local;   //(Tomba build 11, docs/09)
    return (u32)bank[local >> 19] << 19 | (u32)(n19)local;
  }

  auto read(n1 upper, n1 lower, n24 address, n16 data) -> n16 override {
    if(mdp.on) { n16 v; if(mdp.read((u32)(n22)address & ~1u, v)) return v; }   //(MD+ answers before the mapper)
    if(dmOn) {
      const u32 a = (u32)(n22)address & ~1u;
      static int dslog = getenv("DOOMSFX_LOG") ? atoi(getenv("DOOMSFX_LOG")) : 0;
      if(a >= 0x3ffc00 && dslog > 0) { dslog--; print("[doomsfx] ", cpu.active() ? "68000" : m32x.shm.active() ? "SH2 M" : "SH2 S", " read ", hex(a, 6L), " PC ", hex(cpu.active() ? 0u : (u32)(m32x.shm.active() ? m32x.shm.regs.PC : m32x.shs.regs.PC), 8L), "\n"); }
      if(a >= 0x3ffc00 && a < 0x3ffe00) sfx_byte(dm, (u8)((a - 0x3ffc00) >> 1));   //(a command: map_ssf still answers)
      else if(a >= 0x3ffe00) return (n16)sfx_status(dm, (int)((a >> 1) & 15));
    }
    if(cells.on) {
      if(huc.pcLow) { spTrap(2, {"the PC Engine's CPU at $", hex(huc.pcAt, 4L), " at a frame's end (the I/O page) after having run above $2000"}); huc.pcLow = 0; }
      n22 local = address;
      if(huc.on && huc.psgFn && !huc.psgNow) huc.psgRelease(vdp.vcounter(), [&](u32 l, u16 w) { ram.write(offset(l) >> 1, w); invalidate(offset(l), 2); });   //(docs/55: a frame's PSG writes a vertical blank)
      if(huc.on && huc.pace) {   //(Sapphire docs/55) the stand-in's game at its own rate: one frame for each vertical blank passed, while the SH2 allows
        const u32 vc = vdp.vcounter();
        if(vc < huc.lastVc && huc.credit < 2) huc.credit++;
        huc.lastVc = vc;
        if(huc.credit && cells.live_ && huc.pictures < huc.want) {
          huc.credit--;
          huc.produce(huc.pictures + 1, [&](u32 l, u16 w) { ram.write(offset(l) >> 1, w); invalidate(offset(l), 2); });
          cells.liveTotal = huc.produced;
        }
      }
      if(huc.psgFn && local >= 0x07f000 && local < 0x07f900) {   //DIAG (Sapphire docs/55, ARES_PSGRING_LOG): how far behind the ring's reader is
        static int on = -1; if(on < 0) on = getenv("ARES_PSGRING_LOG") != nullptr;
        if(on) { static u32 reads, counts, worst, over, readerAbs; reads++;
          if(local >= 0x07f100) { u32 idx = (local - 0x07f100) >> 1, abs = huc.psgCount - ((huc.psgCount - idx) & 1023); if(abs < huc.psgCount && abs + 1 > readerAbs) readerAbs = abs + 1; }
          else if(local == 0x07f002) { counts++; u32 back = huc.psgCount - readerAbs; if(back > worst) worst = back;
            { static u64 last; const u64 nowS = aresPcmRawSamples; if(last && nowS - last > 8138) fprintf(stderr, "psg ring: no read of the count for %.2f s (to capture time %.2f s; %u writes waiting)\n", (nowS - last) / 32552.0, nowS / 32552.0, back); last = nowS; }
            if(back > 1024) { over++; fprintf(stderr, "psg ring: the reader %u writes behind at write %u (more than the ring holds)\n", back, huc.psgCount); readerAbs = huc.psgCount - 1024; } }
          if(reads % 40000 == 0) fprintf(stderr, "psg ring: %u reads of the count, %u writes so far; the reader's most behind %u; over the ring %u times\n", counts, huc.psgCount, worst, over);
        }
      }
      if(local >= SapphireCells::LiveAt && local < SapphireCells::End) return cells.readStore(local);
      if(local >= 0x1c0000 && local < 0x200000) {
        u32 off = local - 0x1c0000, r = off >> 1 & 0xff;
        if(off & 0x20000) {
          u32 v = off >> 9 & 0xff;
          if(huc.on && cells.live_ && r == 0xcd && (v & 0x04)) {   //(docs/60: as the cores - RUN + SELECT is the PC Engine's reset pair)
            spTrap(3, "SELECT asked by the SH2: a PC Engine CD core never gives it (RUN + SELECT is the PC Engine's reset)"); v &= 0xfb; }
          //(Sapphire docs/63) the save port: 2 KB at the battery RAM (bank 31) + 0x1000, which the EverDrive's OS keeps on the SD
          //card - as the cart core's (fpga/gotcore): 0xd4 / 0xd5 the address, 0xd6 a byte written there and the address stepped
          //(an even byte the word's high half, as the 68000 sees the bank)
          if(huc.on && cells.live_ && (r == 0xd4 || r == 0xd5 || r == 0xd6)) {
            if(r == 0xd4) huc.saveAt = (huc.saveAt & 0x700) | v;
            else if(r == 0xd5) huc.saveAt = (huc.saveAt & 0xff) | (v & 7) << 8;
            else { u32 b = 0x1000 + huc.saveAt, w = 31 << 18 | b >> 1; n16 o = ram[w]; ram.write(w, b & 1 ? (n16)((o & 0xff00) | v) : (n16)((o & 0x00ff) | v << 8)); huc.saveAt = (huc.saveAt + 1) & 0x7ff; }
            return data;
          }
          if(cells.live_ && huc.write(r, v)) return data;   //(the pad only after the unlock: a start-up scan of the window wrote it 0-255)
          if(huc.on && cells.live_ && r == 0xca) {   //(docs/46: only after the unlock - the start-up scan wrote 0xca 0-255, and the pictures it made went into the ring before the disc's loads; the pictures the SH2 will want: written before the store reads them)
            u32 at = cells.sh2At + (u8)(v - cells.sh2At);
            if(huc.pace) {   //(docs/55: the frames ahead are made one a vertical blank, below; what the SH2 reads now must be there)
              huc.want = at + huc.lead;
              if(huc.pictures < at) { huc.burst += at - huc.pictures; huc.produce(at, [&](u32 l, u16 w) { ram.write(offset(l) >> 1, w); invalidate(offset(l), 2); }); cells.liveTotal = huc.produced; }
            } else {
            huc.produce(at + huc.lead, [&](u32 l, u16 w) { ram.write(offset(l) >> 1, w); invalidate(offset(l), 2); });
            cells.liveTotal = huc.produced;
            }
          }
          const bool wasLive = cells.live_;
          cells.write(r, v, [&](u32 l) -> u16 { return ram[offset(l) >> 1]; });
          //(Sapphire docs/53: the unlock itself starts the CPU - its first pictures are in the ring before the SH2 reads it.
          //Until now they came only with the first 0xca, which the SH2 sent after a picture's end found in the ring's old
          //contents - the EverDrive menu's wipe pattern has some; a packed launcher's 0xFF fill has none: a black screen)
          if(huc.on && cells.live_ && !wasLive) {
            huc.produce(huc.lead, [&](u32 l, u16 w) { ram.write(offset(l) >> 1, w); invalidate(offset(l), 2); });
            cells.liveTotal = huc.produced;
          }
        }
        else if(huc.on && r == 0xcc) return (n16)huc.samples;   //(docs/44: the PWM samples written so far)
        else if(huc.on && cells.live_ && r == 0xd7) { u32 b = 0x1000 + huc.saveAt; n16 o = ram[31 << 18 | b >> 1]; huc.saveAt = (huc.saveAt + 1) & 0x7ff; return (n16)(b & 1 ? o & 0xff : o >> 8); }   //(docs/63: the save port's read)
        else if(huc.on && cells.live_ && r == 0xd8) return (n16)(huc.peekFn ? huc.peekFn(huc.pokeAt) : 0xff);   //(docs/63: the peek)
        else if(!cells.live_) {}
        else if(r == 0xc7) return cells.bits();
        else if(r == 0xc9) return (n16)cells.lockedAt;
      }
    }
    if(aceOn) {
      n22 local = address;
      if(local >= 0x1c0000) if(local < 0x200000) {
        { static int nl; if(getenv("ARES_ACE_WHO") && nl++ < 8) fprintf(stderr, "ace who: %s (PC %08x) reads %06x (port %05x)\n", cpu.active() ? "68000" : (m32x.shm.active() ? "master" : "secondary"), cpu.active() ? 0u : (u32)(m32x.shm.active() ? m32x.shm.regs.PC : m32x.shs.regs.PC), (u32)address, (u32)(local - 0x1c0000)); }   //DIAG (Sapphire docs/52)
        n16 d = ace.access(local - 0x1c0000, ram, ram.size());
        if(ace.poked >= 0) {  //a poke: the windows that show it see the new byte (the SH2s' code included)
          u32 word = (u32)ace.poked >> 1;
          { static s64 wa = -2; static int nlog; if(wa == -2) { wa = -1; if(auto e = getenv("ARES_CART_WATCH")) wa = strtoll(e, nullptr, 0); }   //DIAG (Sapphire docs/52)
            if(wa >= 0 && (s64)(word >> 18) == (wa >> 19) && nlog++ < 20) fprintf(stderr, "cart watch: the card engine poked %06x (port %05x)\n", (u32)ace.poked, (u32)(local - 0x1c0000)); }
          for(u32 n : range(8)) if(bank[n] == word >> 18) invalidate(n << 19 | (word << 1 & 0x7ffff), 2);
        }
        return d;
      }
    }
    if(geoOn) { u32 local = (n22)address; if(local >= 0x180000 && local < 0x200000) return geoAccess(local & ~1u); }
    u32 word = offset(address) >> 1;
    if(rayPresent && !cpu.active()) {  //an SH2 read the compositor answers (fpga-rayman)
      uint16_t v;
      if(rfx_read(&ray, (u32)(n22)address, &v)) return v;
    }
    if(neo) {                                         //the core's window (neo68k): a cart address range, or a bank
      u32 local = (n22)address;
      if(neo->windowAddr) {
        if(local >= neo->windowAddr && local < neo->windowAddr + 0x38000) {
          if(neo->on) return neo->windowRead(local - neo->windowAddr);
          u32 o = local - neo->windowAddr;            //off: the key, and the read itself the cart's (map_ssf's)
          if(o >= 0x36000) {
            u32 k = (o - 0x36000) >> 1, cmd = k >> 8, val = k & 0xff;
            if(neo->key1 && cmd == 7 && val == 0) { neo->on = true; neo->resetPending = true; neo->run = false; neo->key1 = false; }
            else neo->key1 = cmd == 7 && val == 3;
          }
        }
      }
      else if(word >> 18 == neo->window) return neo->windowRead(word << 1 & 0x7ffff);
    }
    if(huc.on && cells.live_ && word >> 18 >= 16 && word >> 18 <= 30) {   //(Sapphire docs/60: chip 1 the engine's once it runs)
      spTrap(0, {"the console read PSRAM chip 1 (bank ", word >> 18, ", +", hex((word & 0x3ffff) << 1, 5L), ") after the start: the engine's (the System Card, track 2) - read as 0xFFFF"});
      return 0xffff;
    }
    if(sapx) {
      u32 off = (word & 0x3ffff) << 1; n16 v;
      if(word >> 18 == SxBank && sxRead(off, v)) return v;
      if(sx.on && word >> 18 >= 16 && word >> 18 <= 30 && word >> 18 != SxBank) {   //(chip 1 the engine's once started)
        sxTrap(0, {"the console read PSRAM chip 1 (bank ", word >> 18, ", +", hex((word & 0x3ffff) << 1, 5L), ") after the start: on the cart the engine owns it (the card, the System Card) - read as 0xFFFF"});
        return 0xffff;
      }
    }
    if(rrfx) {
      u32 local = (n22)address; u16 v;
      if(rfx.read(local, v, rrNowUs(), m32x.stats.fbRead + m32x.stats.fbWrite + m32x.stats.sdramRead + m32x.stats.sdramWrite, [&](u32 a) -> u16 { return (u16)ram[a >> 1]; })) return v;
    }
    if(shfx) { u16 v; if(sh.read((u32)(n22)address & ~1u, v)) return v; }
    if(m92fx) { u16 v; u32 o = offset(address) & ~1u; if(mf.read(o >> 19, o & 0x7ffff, !cpu.active(), mfNow(), v)) return v; }
    if(orfx) {
      u32 local = (n22)address; u16 v;
      if(fx.read(local, v, nowUs(), [&](u32 a) -> u16 { return (u16)ram[a >> 1]; })) return v;
      if(fx.on && bank[local >> 19] >= 16 && bank[local >> 19] != 31 && fx.f)   //(the second PSRAM: the core's, while it is on;
                                                                            // bank 31 is the battery RAM, map_ssf's mem_ce 2)
        fx.t.trap(OrFxTraps::ROM1_READ, fx.f->frames, nowUs(), "cart 0x%06x is bank %u", local, (u32)bank[local >> 19]);
    }
    if(ordbg) {
      u32 local = (n22)address; u64 us = nowUs();
      if(local >> 16 == 0x3e) {
        uint8_t b8[8]; for(u32 n : range(8)) b8[n] = bank[n];
        uint16_t v; if(od.read(local & 0xffff, v, b8, writeEnable, us)) return v;
      } else od.access(offset(address), false, 0, local >> 19, us);
    }
    if(mxOn) {
      n16 v;
      if(word >> 18 == MxBank && mxRead((word & 0x3ffff) << 1, v)) return v;
      if(mx.on && word >> 18 >= 16 && word >> 18 <= 30 && word >> 18 != MxBank) {
        mxTrap(0, {"the console read PSRAM chip 1 (bank ", word >> 18, ") after the start: on the cart the engine owns it - read as 0xFFFF"});
        return 0xffff;
      }
    }
    if(gotx) {
      u32 off = (word & 0x3ffff) << 1; n16 v;
      if(word >> 18 == GxBank && gxRead(off, v)) return v;
      if(gx.on && word >> 18 >= 16 && word >> 18 <= 30 && word >> 18 != GxBank) {   //(docs/44-45: chip 1 the engine's once started)
        gxTrap(0, {"the console read PSRAM chip 1 (bank ", word >> 18, ", +", hex((word & 0x3ffff) << 1, 5L), ") after the start: on the cart the engine owns it - read as 0xFFFF"});
        return 0xffff;
      }
    }
    if(dracx && dx.armed) {   //(DraculaX docs/124, the core's step 21: map_ssf's until the key, as the cores that work on the console)
      u32 b = word >> 18, off = (word & 0x3ffff) << 1; n16 v;
      if(b == bank[7] && dxRead7(off, v)) return v;
      if(b == bank[6] && dxRead6(off, v)) return v;
      //(DraculaX docs/171: map_ssf_dx gives chip 1 - banks 16-30 - to the engine once it is started: the System
      //Card is read there.  The console's reads of those banks then get whatever the engine is reading: not theirs)
      if(dx.on && b >= 16 && b <= 30) {
        dxTrap(0, {"the console read PSRAM chip 1 (bank ", b, ", +", hex(off, 5L), ") after the start: on the cart the engine owns it - read as the engine's bus (0xDEAD ^ word here)"});
        return (n16)(0xdead ^ word);
      }
    }
    if(cfxOn && !cpu.active() && (u32)(n22)address >= 0x3e0000) {   //(fpga-cartfx: the compositor's window, once keyed)
      n16 v;
      if(cfxRead((u32)(n22)address, v)) return v;
    }
    if(dsOn) {   //(dvfx2: the sound core's window, before the renderer's - the core answers its status renderer on or off)
      const u32 a = (u32)(n22)address & ~1u;
      if(a >= 0x3dc000 && a < 0x3dc400) {
        static int dslog = getenv("DVSFX_LOG") ? atoi(getenv("DVSFX_LOG")) : 0;
        if(a < 0x3dc200) {
          if(dslog > 0) { dslog--; print("[dvsfx] byte ", hex((a - 0x3dc000) >> 1, 2L), "\n"); }
          const u8 b = (u8)((a - 0x3dc000) >> 1);
          //(dvfx2 is the kit 2 core: the music's commands are bad bytes there; the model counts them so by its own rule
          // only as kit 3, so they are dropped here - a game asks the kit before it sends them)
          if(dsKit3 || b < 0xd0) dvsfx_byte(ds, b);
        } else {
          const int k = (int)((a >> 1) & (dsKit3 ? 15 : 7));
          return (n16)(k == 1 && !dsKit3 ? 2 : dvsfx_status(ds, k));
        }
      }
    }
    if(stOn) {   //(dvfx5: the store, before the renderer's window)
      const u32 a = (u32)(n22)address & ~1u;
      if(a >= 0x3dc400 && a < 0x3dc600) {
        const u8 b = (u8)((a - 0x3dc400) >> 1);
        if(st.op == 0) {
          st.got = 0;
          if(b == 0xa0) st.op = 1; else if(b == 0xa1) st.op = 2; else if(b == 0xa2) st.op = 3; else st.bad++;
        } else if(st.op == 1) {
          if(st.got == 0) st.ptr = (st.ptr & ~0xffu) | b;
          else if(st.got == 1) st.ptr = (st.ptr & ~0xff00u) | b << 8;
          else { st.ptr = (st.ptr & 0xffffu) | (b & 3) << 16; st.op = 0; }
          st.got++;
        } else if(st.op == 2) {
          if(st.got == 0) st.cnt = b;
          else { st.cnt |= b << 8; st.op = st.cnt ? 4 : 0; }
          st.got++;
        } else if(st.op == 3) {
          st.page = b & 7; st.op = 0;
        } else {
          st.mem[st.ptr & 0x3ffff] = b; st.ptr = (st.ptr + 1) & 0x3ffff; st.bytes++;
          if(--st.cnt == 0) st.op = 0;
        }
        return (n16)0xffff;
      }
      if(a >= 0x3dc600 && a < 0x3dc800) {
        switch((a >> 1) & 15) {
        case 0: return (n16)0x5354;
        case 1: return (n16)1;
        case 2: return (n16)0;
        case 3: return (n16)st.bytes;
        case 4: return (n16)st.bad;
        case 5: return (n16)st.ptr;
        case 6: return (n16)(st.page << 2 | st.ptr >> 16);
        }
        return (n16)0;
      }
      if(dvOn && a >= 0x3d4000 && a < 0x3dc000) {
        const u32 o = st.page * 0x8000 + (a - 0x3d4000);
        return (n16)(st.mem[o] << 8 | st.mem[o + 1]);
      }
    }
    if(ltOn) {   //(dvfx4: the lights' core's window, before the renderer's)
      const u32 a = (u32)(n22)address & ~1u;
      if(a >= 0x3dc800 && a < 0x3dd000) {
        if(a < 0x3dca00) {
          const u8 b = (u8)((a - 0x3dc800) >> 1);
          if(lt.op == 0) {
            lt.got = 0;
            if(b == 0xb0) lt.op = 1; else if(b == 0xb1) lt.op = 2; else lt.bad++;
          } else if(lt.op == 1) {
            if(lt.got == 0) { lt.a[0] = b; lt.got = 1; }
            else {
              lt.x0 = (s8)lt.a[0]; lt.y0 = (s8)b; lt.n = 0; lt.dirty = true; lt.op = 0; lt.cmds++; lt.cells = 0;
              if(lt.timed) lt.busyUntil = max(lt.busyUntil, cfxNow()) + 264 * 20;
            }
          } else {
            if(lt.got < 3) lt.a[lt.got++] = b;
            else {
              if(lt.n >= DVLT_MAXLIGHTS) lt.bad++;
              else {
                auto& q = lt.l[lt.n++];
                q.x = (s8)lt.a[0]; q.y = (s8)lt.a[1]; q.r = lt.a[2] & 15;
                q.xoff = (s8)((b & 15) << 4) >> 4; q.yoff = (s8)(b & 0xf0) >> 4;
                lt.dirty = true;
                if(lt.timed) {
                  uint8_t tmp[DVLT_W * DVLT_W];
                  long c = dvlt_window(lt.x0, lt.y0, &q, 1, tmp);
                  lt.busyUntil = max(lt.busyUntil, cfxNow()) + (u64)(c * 324);   //16.2 clocks of 20 ns a cell
                }
              }
              lt.op = 0; lt.cmds++;
            }
          }
          //(a command read answers as any read of the area does: falls through)
        } else {
          if(lt.dirty) { lt.cells = dvlt_window(lt.x0, lt.y0, lt.l, lt.n, lt.win); lt.dirty = false; }
          if(a < 0x3dcc00) {
            switch((a >> 1) & 7) {
            case 0: return (n16)0x4c54;
            case 1: return (n16)1;
            case 2: return (n16)(lt.n << 6 | lt.n | (lt.timed && cfxNow() < lt.busyUntil ? 0x8000 : 0));
            case 3: return (n16)lt.cmds;
            case 4: return (n16)lt.bad;
            case 5: return (n16)lt.cells;
            default: return (n16)0xa55a;
            }
          }
          const u32 w = (a >> 1) & 255;
          return (n16)(lt.win[4 * w] << 12 | lt.win[4 * w + 1] << 8 | lt.win[4 * w + 2] << 4 | lt.win[4 * w + 3]);
        }
      }
    }
    if(dvOn && !cpu.active() && (u32)(n22)address >= 0x3c0000) {   //(dvfx: the renderer's window, once keyed)
      n16 v;
      if(dvRead((u32)(n22)address, v)) return v;
    }
    if(dmOn && bank[(u32)(n22)address >> 19 & 7] >= 16) {   //(doomsfx: map_doomsfx.sv gives the second PSRAM's pins to the core - no CPU
      //can read or write banks 16-31 with it; the console's TRMUSIC1 read 2 MB there wrong, run 5E40)
      static bool said = false;
      if(!said) { said = true; print("[doomsfx TRAP] a CPU read bank ", (u32)bank[(u32)(n22)address >> 19 & 7], ": the sound core has that chip, on the console the word is not the bank's\n"); }
      return (n16)0xd0d0;
    }
    //(edio: the MCU is copying from the SD card. Only the chip it writes to is taken: an SH2 read banks 0-15 right while a copy
    //went into banks 16-19 (console, 29 Dec 2026, SDCard-DeepStorage writeprobe run 5E32), and while it went into the SRAM chip:
    //0 of 25 million words wrong (TRMUSIC1, run 5E40))
    if(!cpu.active() && edio.copying() && (edio.copyAddr >> 23 & 3) < 2 && (edio.copyAddr >> 23 & 1) == (u32)(bank[(u32)(n22)address >> 19 & 7] >= 16)) {
      static bool said = false;
      if(!said) { said = true; print("[edio TRAP] an SH2 read the cart (", hex((u32)(n22)address, 6L), ") while the SD card's copy ran: on the console it reads rubbish (0xD0D0) - BootCamp docs/15 rule 3\n"); }
      return (n16)0xd0d0;
    }
    if(usb.period) { u16 v; if(usb.take(word, nowUs(), ram.size(), [&](u32 i) -> u16 { return (u16)ram[i]; }, v)) return v; }
    if(tbOn && !cpu.active() && (u32)(n22)address >= 0x3e0000) {   //(Tomba CD32X: the engine's window, once keyed)
      n16 v;
      if(tbRead((u32)(n22)address, v)) {
        //(TOMBA_PORTLOG=file: every access the engine answers at 0x3F0000 on - time in ns, address, the word given -
        // for tools/cpu/tb_port, which plays them into the Verilog)
        static FILE* pl = [] { auto e = getenv("TOMBA_PORTLOG"); return e ? fopen(e, "w") : (FILE*)nullptr; }();
        if(pl && ((u32)(n22)address & 0x3ffffe) >= 0x3f0000) fprintf(pl, "%llu %06x %04x\n", (unsigned long long)cfxNow(), (u32)(n22)address & 0x3ffffe, (u32)v);
        return v;
      }
    }
    if(tbB12 && tb.on && !tb.cpu.stop) tbCpu(cfxNow());   //(build 12: the PS1's CPU writes the PSRAM the console reads)
    if(!cpu.active()) {  //an SH2 (the 68000 reads through Bus / the 32X wrapper on its own thread)
      //(the thread clock plus the recompiler's cycles not yet stepped: a run of blocks steps at least 200 SH2
      // cycles, ~8.7 us, at once - against a 1 us Window, cpu.clock() compared with the bare clock() missed)
      auto& sh = m32x.shm.active() ? m32x.shm : m32x.shs;
      bool rc = SH2::Accuracy::Recompiler && sh.recompiler.enabled;
      u64 now = sh.clock() + (rc ? (u64)sh.regs.CCR * sh.scalar() : 0);
      sh2Word = word;
      sh2Clock = now;
      if(distLast && now + Window >= distFirst && now <= distLast + Window) {  //inside a burst
        corrupt(word, distData);
        return 0;
      }
    }
    return ram[word];
  }

  auto writeBus(n1 upper, n1 lower, n24 address, n16 data) -> void override {
    if(upper && lower) mdp.write((u32)(n22)address & ~1u, data);   //(mdp.sv takes a word write)
  }

  auto vblank(bool line) -> void override {
    if(line) mdp.frame(Region::PAL() ? 49.701 : 59.923);
    if(line) mfFrames++;
    if(line && oxStream) {   //(orfx kit 15)
      oxOwed += 44100.0 / (Region::PAL() ? 49.701 : 59.923);
      u32 n = (u32)oxOwed; oxOwed -= n;
      auto word = [](void* c, uint32_t at) -> uint16_t { return (uint16_t)((EverDrivePro*)c)->ram[(0x800000 + at) >> 1]; };
      while(n--) { int16_t l, r; orfx_snd_tick(&fx.snd, word, this, &l, &r); oxStream->frame(l / 32768.0, r / 32768.0); }
    }
    if(line && dsOn && dsStream) {   //(dvfx2: the frame's samples, the commands of the frame taken at their reads)
      dsOwed += 44100.0 / (Region::PAL() ? 49.701 : 59.923);
      u32 n = (u32)dsOwed; dsOwed -= n;
      while(n--) { int16_t l, r; dvsfx_tick(ds, dsBank.data(), (uint32_t)dsBank.size(), &l, &r); dsStream->frame(l / 32768.0, r / 32768.0); }
    }
    if(line && dmOn && dmStream) {   //(doomsfx: the frame's samples, the commands of the frame taken at their reads)
      dmOwed += 44100.0 / (Region::PAL() ? 49.701 : 59.923);
      u32 n = (u32)dmOwed; dmOwed -= n;
      //the MCU has the SRAM chip for its copies: the core plays from its queue meanwhile. The frame's samples are made
      //here all at once, so the frame's copies are taken as one stretch at its start (kit 6: a busy bit read once a
      //frame kept the chip for the whole frame whenever a copy ran at that moment - samples held that the console's
      //core, with 2 ms copies, never holds)
      u32 busyN = (u32)(edio.sramUs * 441 / 10000); edio.sramUs = 0;
      while(n--) { dm->ring_busy = busyN != 0; if(busyN) busyN--; int16_t l, r; sfx_tick(dm, dmBank.data(), (uint32_t)dmBank.size(), &l, &r); dmStream->frame(l / 32768.0, r / 32768.0); }
    }
  }

  auto unload() -> void override {
    if(m92fx) mf.report();
    mdp.unload(cartridge->node);
    if(oxStream) { cartridge->node->remove(oxStream); oxStream.reset(); }
    if(dsStream) { cartridge->node->remove(dsStream); dsStream.reset(); }
    if(dmStream) { cartridge->node->remove(dmStream); dmStream.reset(); }
  }

  auto write(n1 upper, n1 lower, n24 address, n16 data) -> void override {
    if(mdp.on && upper && lower) mdp.write((u32)(n22)address & ~1u, data);
    if(sapx && offset(address) >> 19 == SxBank) sxWrite((offset(address) & 0x7ffff), upper, lower, data);
    if(sapx && sx.on && offset(address) >> 19 >= 16 && offset(address) >> 19 <= 30 && offset(address) >> 19 != SxBank) {
      sxTrap(1, {"the console wrote PSRAM chip 1 (bank ", offset(address) >> 19, ") after the start: on the cart the engine owns it - write lost"});
      return;
    }
    if(shfx && sh.write((u32)(n22)address & ~1u, upper, lower, data)) return;
    if(m92fx) { u32 o = offset(address) & ~1u; mf.write(o >> 19, o & 0x7ffff, data, mfNow()); }
    if(ordbg && ((u32)(n22)address >> 16) != 0x3e) od.access(offset(address), true, data, (u32)(n22)address >> 19, nowUs());
    if(mxOn && offset(address) >> 19 == MxBank) mxWrite(offset(address) & 0x7ffff, data);
    if(mxOn && mx.on && offset(address) >> 19 >= 16 && offset(address) >> 19 <= 30 && offset(address) >> 19 != MxBank) {
      mxTrap(2, {"the console wrote PSRAM chip 1 (bank ", offset(address) >> 19, ") after the start: on the cart the engine owns it - write lost"});
      return;
    }
    if(gotx && offset(address) >> 19 == GxBank) gxWrite((offset(address) & 0x7ffff), upper, lower, data);   //(map_got takes any write there, docs/36)
    if(gotx && gx.on && offset(address) >> 19 >= 16 && offset(address) >> 19 <= 30 && offset(address) >> 19 != GxBank) {
      gxTrap(1, {"the console wrote PSRAM chip 1 (bank ", offset(address) >> 19, ") after the start: on the cart the engine owns it - write lost"});
      return;
    }
    if(huc.on && cells.live_) {   //(Sapphire docs/60: the same)
      u32 b = offset(address) >> 19;
      if(b >= 16 && b <= 30) { spTrap(1, {"the console wrote PSRAM chip 1 (bank ", b, ") after the start: the engine's - write lost"}); return; }
    }
    if(dracx && dx.on) {   //(DraculaX docs/171: chip 1 the engine's once started; its windows 6 and 7 still the core's)
      u32 b = offset(address) >> 19;
      if(b >= 16 && b <= 30 && b != bank[6] && b != bank[7]) {
        dxTrap(1, {"the console wrote PSRAM chip 1 (bank ", b, ") after the start: on the cart the engine owns it - write lost"});
        return;
      }
    }
    if(cfxOn && cfx.on && cpu.active()) {   //(fpga-cartfx: the engine reads the PSRAM while it composes)
      u64 now = cfxNow();
      cfxDrain(now);
      if(cfxQn || cfxBusy > now)
        cfxTrap(1, {"the 68000 wrote the cart (bank ", offset(address) >> 19, ") while the engine composes - it reads the PSRAM then: no GO before a load ends"});
    }
    if(!writeEnable || writeProtect) return;
    if(tbW3On && ((u32)(n22)address >> 19) == 3) return;   //(Tomba build 11: window 3 takes no writes while it shows its bank)
    u32 word = offset(address) >> 1;
    if(dracx && word >> 18 == bank[7]) dxWrite7((word & 0x3ffff) << 1, upper, lower, data);   //(the bank's memory too)
    { static s64 wa = -2; if(wa == -2) { wa = -1; if(auto e = getenv("ARES_CART_WATCH")) wa = strtoll(e, nullptr, 0); }   //DIAG (Sapphire docs/52)
      if(wa >= 0 && (s64)word == (wa >> 1)) fprintf(stderr, "cart watch: %06x <- %04x (bus address %06x, upper %d lower %d)\n", (u32)wa, (u32)data, (u32)address, (int)upper, (int)lower); }
    if(upper) ram[word].byte(1) = data.byte(1);
    if(lower) ram[word].byte(0) = data.byte(0);
    if(dvOn) dvPoke(word);   //(dvfx: the renderer's byte copy of the PSRAM)
    u32 local = (n22)address;
    invalidate(local & ~1u, 2);
    //DIAG (Sapphire docs/51): ARES_CART_DUMP=<cart offset>:<bytes>:<file> - when the block's last word is written (a
    //command 101 block ends there), the block is appended to <file> with its count before it (u32): what the
    //owner's USB script would read with edlink memrd
    static s64 dOff = -2, dLen; static FILE* dFile;
    if(dOff == -2) { dOff = -1; if(auto e = getenv("ARES_CART_DUMP")) { long long o, l; char f[512];
      if(sscanf(e, "%lli:%lli:%511s", &o, &l, f) == 3) { dOff = o; dLen = l; dFile = fopen(f, "wb"); } } }
    if(dOff >= 0 && dFile && (s64)word * 2 == dOff + dLen - 2) {
      static u32 nDump; u32 fr = ++nDump;   //(the block's count)
      fwrite(&fr, 4, 1, dFile);
      for(s64 k = 0; k < dLen / 2; k++) { u16 w = ram[(dOff >> 1) + k]; u8 b[2] = {(u8)(w >> 8), (u8)w}; fwrite(b, 1, 2, dFile); }
      fflush(dFile);
    }
  }

  auto corrupt(u32 word, n16 data) -> void {
    if(ram[word] == data) return;
    ram[word] = data;
    for(u32 n : range(8)) if(bank[n] == word >> 18) invalidate(n << 19 | (word << 1 & 0x7ffff), 2);
  }

  //a 68000 write that went elsewhere (RAM, the VDP, the Mega CD, the 32X) while W = 1: see the top
  auto disturb(n24 address, n16 data) -> void override {
    if(!writeEnable || writeProtect) return;
    if(!Mega32X() || !m32x.io.adapterEnable) return;  //seen with the 32X on; without it: not measured
    if(m32x.dreq.vram) return;  //RV = 1: the 32X holds the SH2s off the cart, so nothing is disturbed
    u64 now = cpu.clock();
    if(!distLast || !near(now, distLast)) distFirst = now;
    distLast = now;
    distData = data;
    if(sh2Clock && near(now, sh2Clock)) corrupt(sh2Word, data);  //the SH2 was on the cart just now
  }

  EdioModel edio;
  //RV as the 68000 has it (a Mega Drive without the 32X: no RV, the block answers)
  auto rvSet() -> bool { return !Mega32X() || !m32x.io.adapterEnable || m32x.dreq.vram; }

  auto readIO(n1 upper, n1 lower, n24 address, n16 data) -> n16 override {
    { static int dbg = getenv("ARES_IO_LOG") ? 1 : 0; if(dbg && (address & 0xffff00) == 0xa13000) printf("[io] r %06x\n", (u32)address); }
    if(sd.kind == "medpro" && address >= 0xa130d0 && address <= 0xa130df) return edio.readIO(address, data);   //(edio: the MCU's FIFO, edio.hpp)
    if(sd.kind == "x7" && sd.x7.owns(address)) return x7 && !rvSet() ? data : sd.x7.readIO(address, data);   //(the X7: RV = 1 only)
    if(x7 && address >= 0xa130f0 && address <= 0xa130ff && rvSet()) return 0x0000;   //(the X7: CTRL0-7 read 0000, console)
    return data;  //the mapper's registers are write-only
  }

  auto writeIO(n1 upper, n1 lower, n24 address, n16 data) -> void override {
    { static int dbg = getenv("ARES_IO_LOG") ? 1 : 0; if(dbg) printf("[io] w %06x %04x %d%d\n", (u32)address, (u32)data, (int)upper, (int)lower); }
    if(sd.kind == "medpro" && address >= 0xa130d0 && address <= 0xa130df) {
      //(MD+ on: the console's MCU leaves the card's commands unread - SDCard-DeepStorage medpro section 4b, 21 Dec 2026.
      // ares says so once and answers anyway; ARES_EDIO_MDP=1 does as the console: the bytes are dropped)
      if(mdp.on && (address & 0xe) == 0) {
        static bool said = false;
        if(!said) { said = true; print("[edio TRAP] a byte to the MCU's FIFO with MD+ on: on the console the MCU never reads it (MD+ and the card exclude each other)\n"); }
        static const bool asConsole = getenv("ARES_EDIO_MDP") && getenv("ARES_EDIO_MDP")[0] == '1';
        if(asConsole) return;
      }
      edio.writeIO(address, upper, lower, data); return;
    }
    if(sd.kind == "x7" && sd.x7.owns(address)) { if(!x7 || rvSet()) sd.x7.writeIO(address, upper, lower, data); return; }
    if(address < 0xa130f0 || address > 0xa130ff) return;
    u32 n = address >> 1 & 7;
    if(ordbg) od.regWrite(n, data);
    if(n == 0) {
      if(!data.bit(15)) return;  //P must be set
      mode32x     = data.bit(14);
      writeEnable = data.bit(13);
      led         = data.bit(12);
      setCart(data.bit(11));
      setBank(0, data.bit(0,4));
      return;
    }
    //the bank is on D0-D4: a word write, or a byte write to the odd address (an even-byte write
    //carries the same byte on D0-D7, but whether the EverDrive takes it is not known)
    if(!lower) return;
    setBank(n, data.bit(0,4));
  }

  auto setBank(u32 n, n5 value) -> void {
    if(bank[n] == value) return;
    bank[n] = value;
    invalidate(n << 19, 0x80000);
  }

  auto setCart(n1 value) -> void {
    cartOff = value;
    cartridge->cartOff = value;  //Cartridge::bootable() follows it at once
  }

  //code the SH2 recompiler built from this window is stale now (the cache-through mirror is never
  //purged by a game, so it has to be dropped here; the cached mirror too, to be safe)
  auto invalidate(u32 local, u32 size) -> void {
    if constexpr(SH2::Accuracy::Recompiler) {
      if(!Mega32X()) return;
      for(u32 address = local & ~0xff; address < local + size; address += 0x100) {
        u32 first = max(address, local), last = min(address + 0x100, local + size);
        u8 bytes = min(last - first, 0xffu);  //one 256-byte pool at a time; 255 covers all of it
        for(u32 mirror : {0x0200'0000u, 0x2200'0000u}) {
          m32x.shm.recompiler.invalidate(mirror | first, bytes);
          m32x.shs.recompiler.invalidate(mirror | first, bytes);
        }
      }
    }
  }

  auto power(bool reset) -> void override {
    mdp.power();
    if(sd.kind == "x7") sd.x7.power();
    if(cfxOn) cfxReset();   //(fpga-cartfx: off until the key)
    if(dvOn) dvReset();     //(dvfx: off until the key)
    if(tbOn) tbReset();     //(Tomba CD32X: off until the key)
    dx = {};   //(dracx: the engine at its reset until the start read)
    od.reset(reset);   //(ordbg: off until its key; the resets counted)
    fx.reset(reset);   //(orfx: off until its key)
    gx = {};   //(gotx: the same; off at the console's reset too, docs/36)
    sx = {};   //(sapx: the same)
    if(auto e = getenv("ARES_ACE")) aceOn = e[0] == '1';
    ace.reset();
    huc.power();
    cells.power();
    if(huc.on) { cells.liveFifo(huc.produced); if(getenv("ARES_HUC_VCHECK")) { cells.checkAt = huc.vramAt; cells.checkPic = huc.vramPic; } }
    if(mxOn) { mxStop(); mx = {}; }   //(mmx: off until the key again)
    if(neo) { neo->run = false; neo->resetPending = true; neo->on = false; neo->key1 = false; }   //held until the key, then run (command 7)
    if(neo) { neo->taken = 1; neo->slot = 1; neo->slotBuf[0] = 0; neo->slotBuf[1] = 1; neo->latest = 0; neo->copying = false; }
    rfx.reset(reset);   //(rrfx: off until its key)
    rfx_reset(&ray);
    for(u32 n : range(8)) bank[n] = n;
    mode32x = 0;
    led = 0;
    if(cdBoot) {
      writeEnable = 1;
      setCart(1);
    } else {
      writeEnable = 0;
      setCart(0);
      if(reset && ramCart && !program.empty()) { wipePSRAM(); putProgram(); }  //launcher: started again from the menu
    }
  }

  auto serialize(serializer& s) -> void override {
    s(ram);
    s(bank);
    s(mode32x);
    s(writeEnable);
    s(led);
    s(cartOff);
    s(sh2Word);
    s(sh2Clock);
    s(distFirst);
    s(distLast);
    s(distData);
    if(rayPresent) {  //the compositor's state (fpga-rayman)
      s(ray.on); s(ray.key); s(ray.ncmd); s(ray.need); s(ray.cmd); s(ray.pic);
      for(auto& row : ray.filled) s(row);
      s(ray.bg); s(ray.bg_addr); s(ray.bg_w); s(ray.bg_v); s(ray.bg_n); s(ray.b_end); s(ray.b_f);
    }
    s(geoParam);
    s(geoIndex);
    s(geoRam);
    s(geoBusy);
    s(geoLast);
    s(geoFrames);
    if(s.reading()) cartridge->cartOff = cartOff;
  }
};
