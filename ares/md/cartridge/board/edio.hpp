//The Mega EverDrive PRO's I/O registers at 0xa130d0 (krikzz's edio: everdrive.h / everdrive.c of mega-ed-pub) and
//the part of its MCU a game uses for files on the SD card: its FIFO commands, '+' '+'^0xff cmd cmd^0xff, then the
//command's bytes.  Modelled (Super Hang-On CD32X FX's saves, its docs/13):
//  0x10 STATUS (answers 0xA5, the last command's result), 0xC0 DISK_INIT, 0xC5 DIR_LD, 0x31 ROM_PATH, 0xC9 FOPN,
//  0xCA FRD, 0xCC FWR, 0xCE FCLOSE, 0xCF FPTR, 0xD0 FINFO, 0xD2 DIR_MK (answered, the folder not made).
//The card is a folder: ARES_EDIO_SD (default: none - every file command fails with 4, "no file", as a card without
//the file).  The ROM's path on it: ARES_EDIO_ROM (default /SHFX.32X).  ARES_EDIO_LOG=1 prints each command.
//Registers: +1 FIFODATA (byte), +2 FIFOSTAT (bit 15 = nothing for the CPU to read, bits 10-0 the bytes there),
//+4 SYSSTAT, +6 TIMER (ms).  0x22 USB_WR goes to the file ARES_EDIO_USB if set.  Not modelled: USB reads, RTC.
//(29 Dec 2026) 0xCD FWR_MEM, the copy the other way: the cart's memory into the file, through the board's 'fetch' hook, busy
//as a FRD_MEM is (the console's rate for it: not measured yet). DIR_MK makes the folder; FOPN 0x30 writes at the end.
//(dvfx branch, DevilutionCD32X FX_04.md, 21 Dec 2026) 0xCB FRD_MEM, the bulk copy (BootCamp docs/15): the MCU writes the
//file's next bytes straight into the cart's PSRAM at an FCI address (bank x 0x80000 = the cart's byte address) - the
//board's 'bulk' hook - and is busy for the console's measured rate, ~5,000 KB/s (2 MB in 404 ms) plus 1 ms a command
//(ARES_EDIO_KBS overrides the rate). SYSSTAT is 0x55A0 | bit 3, a strobe that toggles at each read, | bit 1 while the
//copy runs: krikzz's ed_halt_app waits for 55A8 then 55A0 with bit 1 clear. The board answers the SH2s' cart reads
//with rubbish (0xD0D0, as the console's) while a copy runs into the same 8 MB chip (docs/15 rule 3) and says so ("[edio TRAP]").
struct EdioModel {
  std::vector<u8> rx, tx;                     //rx: CPU -> MCU; tx: MCU -> CPU
  u8 lastStatus = 0;
  FILE* file = nullptr;
  u32 wrLeft = 0, wrBlock = 0;              //a FWR in progress: bytes still to come, in this block
  std::string sdRoot, romPath;
  bool log = false, inited = false;
  u64 t0 = 0;
  //the bulk copy: the board's hooks (its PSRAM, its clock in microseconds)
  void* ctx = nullptr;
  void (*bulk)(void* ctx, u32 addr, const u8* data, u32 n) = nullptr;
  void (*fetch)(void* ctx, u32 addr, u8* data, u32 n) = nullptr;
  u64 (*nowUs)(void* ctx) = nullptr;
  u64 copyUntil = 0; u32 copyAddr = 0, copyLen = 0; u64 copies = 0;
  u64 sramUs = 0;   //the time the copies to the SRAM chip (0x1000000) took, until the board takes it (doomsfx's stream)
  bool strobe = false;
  auto copying() -> bool { return copyUntil && nowUs && nowUs(ctx) < copyUntil; }

  auto init() -> void {
    if(inited) return;
    inited = true;
    if(sdRoot.empty()) if(auto e = getenv("ARES_EDIO_SD")) sdRoot = e;   //(the board's card first: sdcard/sdcard.hpp)
    romPath = getenv("ARES_EDIO_ROM") ? getenv("ARES_EDIO_ROM") : "/SHFX.32X";
    log = getenv("ARES_EDIO_LOG") != nullptr;
  }
  auto host(const std::string& p) -> std::string { return sdRoot + (p.size() && p[0] == '/' ? p : "/" + p); }

  auto readIO(u32 address, n16 data) -> n16 {
    init();
    { static int dead = getenv("ARES_EDIO_DEAD") ? 1 : 0; if(dead) return 0; }   //(ARES_EDIO_DEAD=1: every register reads 0 - an MCU that never answers)
    switch(address & 0xe) {
    case 0x0: { u8 b = 0; if(!tx.empty()) { b = tx.front(); tx.erase(tx.begin()); } return (n16)(b << 8 | b); }
    case 0x2: return (n16)((tx.empty() ? 0x8000 : 0) | std::min<size_t>(tx.size(), 0x7ff));
    case 0x4: { strobe = !strobe; return (n16)(0x55a0 | 0x01 | (strobe ? 0x08 : 0) | (copying() ? 0x02 : 0)); }
    case 0x6: return (n16)(cpu.uptime / 7670);   //(TIMER: milliseconds, as krikzz's base_io.sv counts; up to 29 Dec 2026 a step each read)
    }
    return data;
  }
  auto writeIO(u32 address, n1 upper, n1 lower, n16 data) -> void {
    init();
    if((address & 0xe) != 0x0) return;
    rx.push_back(lower ? (u8)data : (u8)(data >> 8));
    if(getenv("ARES_EDIO_BYTES")) printf("[edio] byte %02x\n", rx.back());
    run();
  }

  //the command parser: runs when enough bytes are there
  auto have(size_t n) -> bool { return rx.size() >= n; }
  auto peek(size_t i) -> u8 { return rx[i]; }
  auto u16at(size_t i) -> u32 { return rx[i] << 8 | rx[i + 1]; }
  auto u32at(size_t i) -> u32 { return rx[i] << 24 | rx[i + 1] << 16 | rx[i + 2] << 8 | rx[i + 3]; }
  auto drop(size_t n) -> void { rx.erase(rx.begin(), rx.begin() + std::min(n, rx.size())); }
  auto put(u8 b) -> void { tx.push_back(b); }
  auto putStr(const std::string& s) -> void { put(s.size() >> 8); put(s.size()); for(char c : s) put((u8)c); }
  auto strAt(size_t i, std::string& s) -> bool {        //a string (u16 length, bytes) at i: false if not all there
    if(!have(i + 2)) return false;
    u32 n = u16at(i); if(!have(i + 2 + n)) return false;
    s.assign(rx.begin() + i + 2, rx.begin() + i + 2 + n); return true;
  }

  static auto crc(u32 c, const u8* d, u32 n) -> u32 {
    c = ~c; while(n--) { c ^= *d++; for(int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xedb88320 : c >> 1; } return ~c;
  }
  auto run() -> void {
    for(;;) {
      if(wrLeft) {                                         //a FWR's data: a block at a time, an answer before each
        if(!have(wrBlock)) return;
        std::vector<u8> b(rx.begin(), rx.begin() + wrBlock); drop(wrBlock);
        if(file) fwrite(b.data(), 1, b.size(), file);
        wrLeft -= wrBlock;
        if(wrLeft) { wrBlock = std::min<u32>(wrLeft, 1024); put(0); }
        else { lastStatus = file ? 0 : 1; if(file) fflush(file); }
        continue;
      }
      while(!rx.empty() && rx[0] != '+') rx.erase(rx.begin());     //(flushes, noise: wait for a command's start)
      if(!have(4)) return;
      if(peek(1) != (u8)('+' ^ 0xff) || peek(3) != (u8)(peek(2) ^ 0xff)) { drop(1); continue; }
      const u8 cmd = peek(2);
      std::string s;
      switch(cmd) {
      case 0x10: drop(4); put(0xa5); put(lastStatus); if(log) printf("[edio] STATUS -> %u\n", lastStatus); break;
      case 0xc0: drop(4); lastStatus = 0; if(log) printf("[edio] DISK_INIT\n"); break;
      case 0xc5: if(!strAt(5, s)) return; drop(7 + s.size()); lastStatus = sdRoot.empty() ? 4 : 0; if(log) printf("[edio] DIR_LD %s\n", s.c_str()); break;
      case 0xd2: if(!strAt(4, s)) return; drop(6 + s.size());
        if(sdRoot.empty()) lastStatus = 4;
        else { std::error_code e; bool there = std::filesystem::exists(host(s), e); lastStatus = there ? 8 : std::filesystem::create_directory(host(s), e) ? 0 : 4; }   //(8: FatFs' FR_EXIST)
        if(log) printf("[edio] DIR_MK %s\n", s.c_str()); break;
      case 0x31: if(!have(5)) return; drop(5); putStr(romPath); lastStatus = 0; if(log) printf("[edio] ROM_PATH -> %s\n", romPath.c_str()); break;
      case 0xc9: {
        if(!strAt(5, s)) return;
        const u8 mode = peek(4); drop(7 + s.size());
        if(file) { fclose(file); file = nullptr; }
        if(!sdRoot.empty()) {
          const std::string h = host(s);
          if(mode & 0x02) file = fopen(h.c_str(), (mode & (0x08 | 0x04)) ? "w+b" : "r+b");   //(FA_OPEN_ALWAYS: the file as it is, written from its start - not appended to)
          else file = fopen(h.c_str(), "rb");
          if(!file && (mode & 0x02) && (mode & 0x10)) file = fopen(h.c_str(), "w+b");
          if(file && (mode & 0x30) == 0x10) fseek(file, 0, SEEK_SET);
          if(file && (mode & 0x30) == 0x30) fseek(file, 0, SEEK_END);
        }
        lastStatus = file ? 0 : 4;
        if(log) printf("[edio] FOPN %s mode %02x -> %u\n", s.c_str(), mode, lastStatus);
        break;
      }
      case 0xca: {
        if(!have(8)) return;
        const u32 n = u32at(4); drop(8);
        if(!file) { put(4); break; }
        std::vector<u8> b(n, 0); size_t got = fread(b.data(), 1, n, file); (void)got;
        put(0); for(u8 c : b) put(c);
        if(log) printf("[edio] FRD %u (%zu)\n", n, got);
        break;
      }
      case 0xcc: {
        if(!have(8)) return;
        const u32 n = u32at(4); drop(8);
        if(log) printf("[edio] FWR %u\n", n);
        if(!n) { lastStatus = 0; break; }
        wrLeft = n; wrBlock = std::min<u32>(n, 1024); put(file ? 0 : 4);
        if(!file) { wrLeft = 0; lastStatus = 4; }
        break;
      }
      case 0xcb: {   //FRD_MEM: address, length (bytes)
        if(!have(12)) return;
        const u32 addr = u32at(4), n = u32at(8); drop(12);
        if(!file) { lastStatus = 4; if(log) printf("[edio] FRD_MEM %06x %u: no file\n", addr, n); break; }
        std::vector<u8> b(n, 0); size_t got = fread(b.data(), 1, n, file);
        if(bulk) bulk(ctx, addr, b.data(), (u32)got);
        static u64 kbs = [] { auto e = getenv("ARES_EDIO_KBS"); return e && atoi(e) > 0 ? (u64)atoi(e) : (u64)5000; }();
        u64 now = nowUs ? nowUs(ctx) : 0;
        copyUntil = now + 1000 + (u64)n * 1000000 / (kbs * 1024);
        copyAddr = addr; copyLen = n; copies++;
        if((addr >> 23 & 3) == 2) sramUs += copyUntil - now;
        lastStatus = 0;   //(a short read: the MCU copies what there is)
        if(log) printf("[edio] FRD_MEM %06x %u (%zu), busy %u us\n", addr, n, got, (u32)(copyUntil - now));
        break;
      }
      case 0xcd: {   //FWR_MEM: address, length (bytes)
        if(!have(12)) return;
        const u32 addr = u32at(4), n = u32at(8); drop(12);
        if(!file || !fetch) { lastStatus = 4; if(log) printf("[edio] FWR_MEM %06x %u: no file\n", addr, n); break; }
        std::vector<u8> b(n, 0); fetch(ctx, addr, b.data(), n);
        lastStatus = fwrite(b.data(), 1, n, file) == n ? 0 : 1; fflush(file);
        static u64 kbs = [] { auto e = getenv("ARES_EDIO_KBS"); return e && atoi(e) > 0 ? (u64)atoi(e) : (u64)5000; }();
        u64 now = nowUs ? nowUs(ctx) : 0;
        copyUntil = now + 1000 + (u64)n * 1000000 / (kbs * 1024); copyAddr = addr; copyLen = n; copies++;
        if(log) printf("[edio] FWR_MEM %06x %u -> %u, busy %u us\n", addr, n, lastStatus, (u32)(copyUntil - now));
        break;
      }
      case 0x1d: {   //MEM_CRC: address, length, the sum to go on from (the cart's memory; which CRC the MCU has is not known: the zip one here)
        if(!have(16)) return;
        const u32 addr = u32at(4), n = u32at(8), base = u32at(12); drop(16);
        std::vector<u8> b(n, 0); if(fetch) fetch(ctx, addr, b.data(), n);
        const u32 c = crc(base, b.data(), n);
        u64 now = nowUs ? nowUs(ctx) : 0; copyUntil = now + 1000 + (u64)n * 1000000 / (5000 * 1024); copyAddr = addr; copyLen = n;
        put(c >> 24); put(c >> 16); put(c >> 8); put(c);
        if(log) printf("[edio] MEM_CRC %06x %u -> %08x\n", addr, n, c);
        break;
      }
      case 0xd1: {   //FCRC: length, the sum to go on from - of the open file, from its place
        if(!have(12)) return;
        const u32 n = u32at(4), base = u32at(8); drop(12);
        if(!file) { put(4); break; }
        std::vector<u8> b(n, 0); size_t got = fread(b.data(), 1, n, file);
        const u32 c = crc(base, b.data(), (u32)got);
        put(0); put(c >> 24); put(c >> 16); put(c >> 8); put(c); lastStatus = 0;
        if(log) printf("[edio] FCRC %u (%zu) -> %08x\n", n, got, c);
        break;
      }
      case 0xce: drop(4); if(file) { fclose(file); file = nullptr; } lastStatus = 0; if(log) printf("[edio] FCLOSE\n"); break;
      case 0xcf: { if(!have(8)) return; const u32 a = u32at(4); drop(8); lastStatus = file && !fseek(file, a, SEEK_SET) ? 0 : 4; if(log) printf("[edio] FPTR %u -> %u\n", a, lastStatus); break; }
      case 0xd0: {
        if(!strAt(4, s)) return;
        drop(6 + s.size());
        FILE* f = sdRoot.empty() ? nullptr : fopen(host(s).c_str(), "rb");
        if(!f) { put(4); if(log) printf("[edio] FINFO %s -> none\n", s.c_str()); break; }
        fseek(f, 0, SEEK_END); u32 size = (u32)ftell(f); fclose(f);
        put(0); put(size >> 24); put(size >> 16); put(size >> 8); put(size); for(int i = 0; i < 5; i++) put(0);
        auto slash = s.find_last_of('/'); putStr(slash == std::string::npos ? s : s.substr(slash + 1));
        if(log) printf("[edio] FINFO %s -> %u\n", s.c_str(), size);
        break;
      }
      case 0x22: {   //USB_WR (ed_cmd_usb_wr): the length (u16, high byte first), the bytes - to ARES_EDIO_USB (neo68k branch: Metal Slug CD32X's USB log)
        if(!have(6)) return;
        const u32 n = u16at(4); if(!have(6 + n)) return;
        static FILE* usb = [] { auto e = getenv("ARES_EDIO_USB"); return e ? fopen(e, "wb") : (FILE*)nullptr; }();
        if(usb) { fwrite(rx.data() + 6, 1, n, usb); fflush(usb); }
        drop(6 + n); lastStatus = 0;
        if(log) printf("[edio] USB_WR %u\n", n);
        break;
      }
      default: drop(4); lastStatus = 0; if(log) printf("[edio] command %02x: not modelled\n", cmd); break;
      }
    }
  }
};
