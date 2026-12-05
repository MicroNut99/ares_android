#pragma once
//R-Type Leo MD-FX / Gun Force II CD-FX (MicroNut99/RType_Leo_MD-FX docs/07): the M92 cart core's window, as a replay.
//The core on the cart (fpga/: MiSTer's M92 core - the V33, GA21/22/23 - with the cart's SRAM and PSRAM, m92_writer.sv,
//m92_window.sv) is not emulated here: its pictures and sound commands come from a recording of the core's own RTL
//(fpga/sim tb_cart TB_DUMP=<file>: each picture's buffer words as the writer published them, each sound command, the
//core's clock at each), played back at the core's time from its start. The pad goes nowhere (counted): the game in
//the recording plays itself. What it checks is the 32X program: the key, the start, the lock, the copy, the
//palette, the sound log, and that nothing reads the cart's ROM once the core runs.
//  M92_REPLAY=<file>   the recording (no file: the window answers, no pictures come)
//  M92_TRACE=1         a line a second
//  M92_FIT=7|8|9|10|16|17   the core: fit 17 (0x010A; failed the game's RAM test on the console, R-Type Leo docs/28 - the default is fit 10b again: fit 16 + an SRAM write never in the
//                      clock after a write - R-Type Leo docs/26), fit 16 (0x0109: fit 10 + a CPU PSRAM read never ahead of a
//                      tile row - docs/23-25); both inside the core: their effect is in the recording (record it from that
//                      fit's RTL, tb_cart TB_DUMP), here only the version changes. The window's SH2 timing: the 32X's
//                      timing key "win" (console: measured from the owner's videos, docs/27), charged per picture read.
//                      Older: fit 7 (version 0x0100: none of fit 8's pause, reset, pokes, player 2), fit 8 (0x0101),
//                      fit 9 (0x0102: + the load port's word 2, the picture's first line of 240 - R-Type Leo docs/09;
//                      the recording was made with it, so here it is only shown), fit 10 (0x0103, the default: GA22's
//                      column cache, docs/11 - inside the core, so nothing here changes but the version; its
//                      registers 10-12, GA22's counts, answer 0)
//Fit 8 (version 0x0101, docs/08): + 0x40180 / + 0x40182 paused / running (the replay stands still), + 0x40184 the core
//reset (the replay from its start), + 0x50000 + (a << 1) / + 0x4C000 + (v << 1) a poke (counted, the last shown), + 0x70000
//+ (b << 1) player 2's inputs (counted)
//The game's RAM (R-Type Leo docs/11, the high scores): the replay has none of its own, so the peek answers from a 64 KB
//model of the CPU's RAM (0xE0000-0xEFFFF): blank (0x00) at the core's start and reset, the pokes written into it, and
//  M92_RAM=<s>:<file>[,<s>:<file>...]   at <s> seconds of the core's time the file (a MAME dump of 0xE0000-0xEFFFF,
//                                       tools/m0/stage.lua's DUMPS) is the RAM, as the game would have written it
//The cart bus side (bank 26, wherever it is mapped; byte offsets in the bank):
//  + 0x00000-0x3FFFF  the locked picture's buffer: + 0 the palette, + 0x200 the info, + 0x400 the frame buffer's image
//  + 0x40000-0x4001F  the registers: front_frame, front, frames, the sound log's pointer, ID 0x4D39, lost, 0x0100, state
//  + 0x40080 (read) start, + 0x40100 + 2b (read) lock b, + 0x41000 the load port (word 0 the board, 1 the DIP switches,
//  0xFF the key 'M92K'), + 0x4E000 the sound log {frame bits 7-0, command}, + 0x60000 + (b << 1) (read) the inputs b
//(no #include here: board.cpp includes this inside namespace ares::MegaDrive - the standard headers are already in)
//
//LIVE (5 Dec 2026, Gunforce2 32X MD+FX docs/27): with the board library m92host (Gunforce2 32X MD+FX tools/m92host: FBNeo's
//M92 driver with the cart's sound board, built as m92host.dll / libm92host.so) the board is not a replay: the game runs,
//from the cart's own PSRAM image (the CPU's ROM with the kit's patches, the tiles, the sprites - no ROM set), at 60 frames
//a second of the console's time; the pad, the DIP switches, the pause, the reset, the pokes and the peek reach it; each
//frame is made the writer's picture (m92_writer.sv's format: numbered colours, the fixed palette past 255, packed past
//35,840 runs) and its sound commands go into the sound log; the effects buffer (+ 0x44000 / + 0x46000 / + 0x48000,
//register 16) reads the cart. The version reported: 0x0219 (Gun Force II, board 6) or 0x0209 (R-Type Leo) - M92_VERSION=
//<hex> another. The library: ARES_M92HOST=<file>, else m92host.dll / libm92host.so beside ares (or in its search path).
//FBNeo's M92 is not MiSTer's core: a green run here is never a pass for the console. M92_LIVE=0: the replay as before.
#if defined(_WIN32)
  #if !defined(_WINDOWS_)
  extern "C" __declspec(dllimport) void* __stdcall LoadLibraryA(const char*);
  extern "C" __declspec(dllimport) void* __stdcall GetProcAddress(void*, const char*);
  extern "C" __declspec(dllimport) unsigned long __stdcall GetModuleFileNameA(void*, char*, unsigned long);
  #define M92_HMODULE void*
  #else
  #define M92_HMODULE HMODULE
  #endif
  static inline void* m92_dlopen(const char* f) { return (void*)LoadLibraryA(f); }
  static inline void* m92_dlsym(void* h, const char* n) { return (void*)GetProcAddress((M92_HMODULE)h, n); }
  static inline ::std::string m92_exedir() { char b[1024] = {}; GetModuleFileNameA(nullptr, b, sizeof b); ::std::string s = b; auto k = s.find_last_of("\\/"); return k == ::std::string::npos ? "" : s.substr(0, k + 1); }
  static constexpr const char* M92_LIBNAME = "m92host.dll";
#else
  #include <dlfcn.h>
  #include <unistd.h>
  static inline void* m92_dlopen(const char* f) { return dlopen(f, RTLD_NOW | RTLD_LOCAL); }
  static inline void* m92_dlsym(void* h, const char* n) { return dlsym(h, n); }
  static inline ::std::string m92_exedir() { char b[1024] = {}; ssize_t n = readlink("/proc/self/exe", b, sizeof b - 1); if(n <= 0) return ""; ::std::string s(b, (size_t)n); auto k = s.find_last_of('/'); return k == ::std::string::npos ? "" : s.substr(0, k + 1); }
  static constexpr const char* M92_LIBNAME = "libm92host.so";
#endif

struct M92Fx {
  static constexpr u32 Bank = 26;
  bool armed = false, on = false, loaded = false;
  u16 board = 0, keyHi = 0, frontFrame = 0, frames = 0, pad = 0;
  u32 dip = 0, lock = 3, front = 3, target = 0, swp = 0;
  u64 t0 = 0;
  u16 slog[512] = {};
  ::std::vector<u16> buf[3];
  struct Pic { u64 us; u16 frame, frames; ::std::vector<u16> w; };   //w: 0x100 palette, 0x100 info (4 used), the image
  struct Snd { u64 us; u16 cmd; };
  ::std::vector<Pic> pics; ::std::vector<Snd> snds; size_t pi = 0, si = 0;
  //what the console did (printed a second with M92_TRACE, and at the end)
  u64 nFx = 0, nLock = 0, nPad = 0, nPic = 0, nReg = 0, nTorn = 0, nShRom = 0, nMdRom = 0, nMdVec = 0, nRomWr = 0, nShown = 0;
  u64 lastTrace = 0;
  int fit = getenv("M92_FIT") ? atoi(getenv("M92_FIT")) : 10;
  bool fit8 = fit >= 8, paused = false;
  u16 top = 8; u64 nSave = 0, nPeek = 0;   //(fit 9's word 2; the 68000's writes to bank 31, the save - docs/11)
  u64 pausedAt = 0, nPoke = 0, nPad2 = 0, nReset = 0; u32 pokeA = 0, lastPoke = 0;
  bool trace = getenv("M92_TRACE") != nullptr;
  //the live board (m92host)
  bool live = false, liveTried = false;
  int (*hInit)(const u8*, u32, int) = nullptr; void (*hReset)() = nullptr; void (*hInputs)(u16, u16, u32) = nullptr;
  void (*hFrame)() = nullptr; const u16* (*hPicture)() = nullptr; int (*hSnd)() = nullptr;
  u8 (*hPeek)(u32) = nullptr; void (*hPoke)(u32, u8) = nullptr;
  u16 (*wordFn)(void*, u32) = nullptr; void* wordCtx = nullptr;   //(the board: the cart's PSRAM word w)
  u16 pad2 = 0, version = 0; u32 frameNo = 0; u64 nextUs = 0, nFrames = 0, nCmd = 0, nFill = 0, nFixed = 0, nPacked = 0;
  u16 fxbuf[512] = {}; u32 fxLo = 0; int fxBusy = 0;
  //the play, recorded (v1.18): every call into the board - a frame with its pad words and DIP switches, a poke, a reset -
  //in m92_last_play.rec beside ares (M92_REC=<file> another, M92_REC=0 none), written anew at each start of the board. The
  //board is deterministic: Gunforce2 32X MD+FX's tools/m92host/m92h_replay plays the file back frame for frame from the
  //same cart file, so a fault seen in ares can be looked at where it happened. ~1 KB a second; no game data in it.
  FILE* rec = nullptr;
  auto recOpen() -> void {
    if(rec) { fclose(rec); rec = nullptr; }
    auto e = getenv("M92_REC"); if(e && e[0] == '0' && !e[1]) return;
    ::std::string f = e ? ::std::string{e} : m92_exedir() + "m92_last_play.rec";
    rec = fopen(f.c_str(), "wb"); if(!rec) return;
    u8 h[12] = {'M', '9', '2', 'R', 'E', 'C', '1', 0, (u8)board, (u8)(board >> 8), (u8)version, (u8)(version >> 8)};
    fwrite(h, 1, sizeof h, rec);
    fprintf(stderr, "[m92] the play is recorded in %s\n", f.c_str());
  }
  auto recF() -> void { if(!rec) return; u8 r[9] = {'F', (u8)pad, (u8)(pad >> 8), (u8)pad2, (u8)(pad2 >> 8), (u8)dip, (u8)(dip >> 8), (u8)(dip >> 16), 0}; fwrite(r, 1, 9, rec); if((nFrames % 300) == 0) fflush(rec); }
  auto recP(u32 a, u8 v) -> void { if(!rec) return; u8 r[5] = {'P', (u8)a, (u8)(a >> 8), (u8)(a >> 16), v}; fwrite(r, 1, 5, rec); }
  auto recR() -> void { if(!rec) return; fputc('R', rec); }
  ::std::vector<u16> pw;   //(the picture being made)
  auto liveLoad() -> bool {
    if(liveTried) return live; liveTried = true;
    if(auto e = getenv("M92_LIVE"); e && e[0] == '0') return false;
    ::std::vector<::std::string> tries;
    if(auto e = getenv("ARES_M92HOST")) tries.push_back(e);
    tries.push_back(m92_exedir() + M92_LIBNAME); tries.push_back(M92_LIBNAME);
    void* h = nullptr;
    for(auto& t : tries) if((h = m92_dlopen(t.c_str()))) { fprintf(stderr, "[m92] the board library: %s\n", t.c_str()); break; }
    if(!h) { fprintf(stderr, "[m92] no board library (%s beside ares, or ARES_M92HOST=<file>): the replay, no game\n", M92_LIBNAME); return false; }
    hInit = (int (*)(const u8*, u32, int))m92_dlsym(h, "m92h_init"); hReset = (void (*)())m92_dlsym(h, "m92h_reset");
    hInputs = (void (*)(u16, u16, u32))m92_dlsym(h, "m92h_inputs"); hFrame = (void (*)())m92_dlsym(h, "m92h_frame");
    hPicture = (const u16* (*)())m92_dlsym(h, "m92h_picture"); hSnd = (int (*)())m92_dlsym(h, "m92h_sndcmd");
    hPeek = (u8 (*)(u32))m92_dlsym(h, "m92h_peek"); hPoke = (void (*)(u32, u8))m92_dlsym(h, "m92h_poke");
    if(!hInit || !hReset || !hInputs || !hFrame || !hPicture || !hSnd || !hPeek || !hPoke) { fprintf(stderr, "[m92] the board library lacks its calls\n"); return false; }
    return live = true;
  }
  auto liveStart() -> void {   //(the key: the board from the cart's PSRAM as it is now)
    if(!wordFn) { fprintf(stderr, "[m92] no PSRAM access: no game\n"); live = false; return; }
    ::std::vector<u8> f(0xB80000);
    for(u32 w = 0; w < f.size() / 2; w++) { u16 v = wordFn(wordCtx, w); f[2 * w] = (u8)(v >> 8); f[2 * w + 1] = (u8)v; }
    int r = hInit(f.data(), (u32)f.size(), (int)(board & 0xff));
    if(r) { fprintf(stderr, "[m92] the board library could not start the game (%d)\n", r); live = false; return; }
    if(auto e = getenv("M92_VERSION")) version = (u16)strtoul(e, nullptr, 16); else version = (board & 0xff) == 6 ? 0x0219 : 0x0209;
    fit = 10; fit8 = true;
    recOpen();
    fprintf(stderr, "[m92] LIVE: %s from the cart's PSRAM, the window as core 0x%04x\n", (board & 0xff) == 6 ? "Gun Force II" : "R-Type Leo", version);
  }
  //m92_writer.sv's picture from the board's 320 x 240
  u16 numOf[32768] = {}; u32 gen[32768] = {}; u32 genNow = 0;
  auto encode(const u16* px) -> void {
    pw.assign(0x300 + 40960, 0);
    const u16* src = px + (u32)top * 320;
    //the colours, in the order met (exact black is 0)
    genNow++; u32 ncol = 0; bool fixed = false;
    for(u32 k = 0; k < 224 * 320 && !fixed; k++) {
      u16 c = src[k] & 0x7fff; if(!c || gen[c] == genNow) continue;
      if(ncol == 255) { fixed = true; break; }
      gen[c] = genNow; numOf[c] = (u16)++ncol; pw[ncol] = c;
    }
    //(the fixed palette, m92_writer.sv: the number RRRGGGBB = the colour's R4-2, G4-2, B4-3; entry i back as R = rrr rr, G = ggg gg, B = bb bb b)
    auto num = [&](u16 c) -> u8 {
      c &= 0x7fff;
      if(fixed) { u32 r = c & 31, g = c >> 5 & 31, bl = c >> 10 & 31; return (u8)((r >> 2) << 5 | (g >> 2) << 2 | (bl >> 3)); }
      return c ? (u8)numOf[c] : 0;
    };
    if(fixed) {
      nFixed++;
      for(u32 i = 0; i < 256; i++) {
        u32 r3 = i >> 5, g3 = i >> 2 & 7, b2 = i & 3;
        u32 r = r3 << 2 | r3 >> 1, g = g3 << 2 | g3 >> 1, bl = b2 << 3 | b2 << 1 | b2 >> 1;
        pw[i] = (u16)(bl << 10 | g << 5 | r);
      }
    }
    //the runs
    u32 n = 0; bool packed = false;
    for(u32 y = 0; y < 224 && !packed; y++) {
      pw[0x200 + y] = (u16)(0x100 + n);
      const u16* l = src + y * 320; u32 x = 0;
      while(x < 320) {
        u8 c = num(l[x]); u32 len = 1;
        while(x + len < 320 && len < 256 && num(l[x + len]) == c) len++;
        if(n >= 35840) { packed = true; break; }
        pw[0x300 + n++] = (u16)((len - 1) << 8 | c); x += len;
      }
    }
    if(packed) {
      nPacked++; n = 35840;
      for(u32 y = 0; y < 224; y++) {
        pw[0x200 + y] = (u16)(0x100 + y * 160);
        for(u32 x = 0; x < 320; x += 2) pw[0x300 + y * 160 + x / 2] = (u16)(num(src[y * 320 + x]) << 8 | num(src[y * 320 + x + 1]));
      }
    }
    pw[0x100] = (u16)n; pw[0x101] = (u16)(fixed ? 256 : ncol); pw[0x102] = (u16)frameNo; pw[0x103] = (u16)((fixed ? 2 : 0) | (packed ? 4 : 0));
    pw.resize(0x300 + n);
  }
  auto liveFrame() -> void {
    recF();
    hInputs(pad, pad2, dip);
    hFrame(); frameNo++; nFrames++;
    for(int c; (c = hSnd()) >= 0; ) { slog[swp & 511] = (u16)((frameNo & 0xff) << 8 | (c & 0xff)); swp = (swp + 1) & 511; nCmd++; }
    encode(hPicture());
    auto& b = buf[target]; ::std::copy(pw.begin(), pw.end(), b.begin());
    front = target; frontFrame = (u16)frameNo; frames++;
    if(front != 0 && lock != 0) target = 0; else if(front != 1 && lock != 1) target = 1; else target = 2;
  }
  u8 gram[0x10000] = {};
  struct RamAt { u64 us; ::std::vector<u8> d; };
  ::std::vector<RamAt> rams; size_t ri = 0;
  auto loadRams() -> void {
    auto e = getenv("M92_RAM"); if(!e) return;
    ::std::string s = e; size_t p = 0;
    while(p < s.size()) {
      size_t c = s.find(',', p); if(c == ::std::string::npos) c = s.size();
      ::std::string it = s.substr(p, c - p); p = c + 1;
      size_t k = it.find(':'); if(k == ::std::string::npos) continue;
      RamAt r{(u64)(atof(it.substr(0, k).c_str()) * 1e6), ::std::vector<u8>(0x10000, 0)};
      FILE* f = fopen(it.substr(k + 1).c_str(), "rb");
      if(!f || fread(r.d.data(), 1, 0x10000, f) != 0x10000) { fprintf(stderr, "[m92] M92_RAM %s: cannot read 64 KB\n", it.c_str()); if(f) fclose(f); continue; }
      fclose(f); rams.push_back(::std::move(r));
      fprintf(stderr, "[m92] M92_RAM: %s at %.1f s\n", it.substr(k + 1).c_str(), rams.back().us / 1e6);
    }
  }

  auto load() -> void {
    loaded = true;
    for(auto& b : buf) b.assign(0x200 + 0x100 + 40960, 0);
    loadRams();
    auto p = getenv("M92_REPLAY");
    if(!p) { fprintf(stderr, "[m92] no M92_REPLAY: the window answers, no pictures\n"); return; }
    FILE* f = fopen(p, "rb");
    if(!f) { fprintf(stderr, "[m92] M92_REPLAY %s: cannot open\n", p); return; }
    char tag[4];
    while(fread(tag, 1, 4, f) == 4) {
      u64 c; if(fread(&c, 8, 1, f) != 1) break;
      if(!memcmp(tag, "M92P", 4)) {
        u16 hd[4]; if(fread(hd, 2, 4, f) != 4) break;
        Pic pc{c / 40, hd[0], hd[1], {}};
        pc.w.assign(0x200, 0);
        if(fread(pc.w.data(), 2, 0x100, f) != 0x100) break;
        if(fread(pc.w.data() + 0x100, 2, 4, f) != 4) break;
        u32 n = pc.w[0x100] <= 40960 ? pc.w[0x100] : 0;
        pc.w.resize(0x200 + 0x100 + n);
        if(fread(pc.w.data() + 0x200, 2, 0x100 + n, f) != 0x100 + n) break;
        pics.push_back(::std::move(pc));
      } else if(!memcmp(tag, "M92S", 4)) {
        u16 cmd; if(fread(&cmd, 2, 1, f) != 1) break;
        snds.push_back({c / 40, cmd});
      } else { fprintf(stderr, "[m92] M92_REPLAY: a bad record\n"); break; }
    }
    fclose(f);
    fprintf(stderr, "[m92] M92_REPLAY %s: %zu pictures (%.1f s), %zu sound commands\n", p, pics.size(),
            pics.empty() ? 0.0 : pics.back().us / 1e6, snds.size());
  }

  //the writer: a picture becomes the front; the next is written into the lowest buffer neither the front nor locked
  //(m92_writer.sv S_PAL) - from then until the next is published that buffer is being written
  auto publish(const Pic& p) -> void {
    auto& b = buf[target];
    ::std::copy(p.w.begin(), p.w.end(), b.begin());
    front = target; frontFrame = p.frame; frames = p.frames;
    if(front != 0 && lock != 0) target = 0; else if(front != 1 && lock != 1) target = 1; else target = 2;
  }
  auto advance(u64 now) -> void {
    if(!on) return;
    if(paused) return;
    if(live) {
      u32 k = 0;
      while(now >= nextUs && k++ < 4) { liveFrame(); nextUs += 1'000'000 / 60; }
      if(now >= nextUs) nextUs = now + 1'000'000 / 60;   //(far behind - a pause of the console's: no catching up)
      if(trace && now - lastTrace >= 1'000'000) {
        lastTrace = now;
        fprintf(stderr, "[m92] LIVE %.1f s: frame %u, sound commands %llu, pad %03x/%03x, locks %llu, picture reads %llu, fixed %llu, packed %llu, fills %llu\n",
          now / 1e6, frameNo, (unsigned long long)nCmd, pad, pad2, (unsigned long long)nLock, (unsigned long long)nPic, (unsigned long long)nFixed, (unsigned long long)nPacked, (unsigned long long)nFill);
      }
      return;
    }
    u64 t = now > t0 ? now - t0 : 0;
    while(pi < pics.size() && pics[pi].us <= t) publish(pics[pi++]);
    while(ri < rams.size() && rams[ri].us <= t) { memcpy(gram, rams[ri].d.data(), 0x10000); if(trace) fprintf(stderr, "[m92] the game's RAM from M92_RAM's %zu\n", ri); ri++; }
    while(si < snds.size() && snds[si].us <= t) { slog[swp & 511] = (u16)((frontFrame & 0xff) << 8 | (snds[si].cmd & 0xff)); swp = (swp + 1) & 511; si++; }
    if(trace && now - lastTrace >= 1'000'000) {
      lastTrace = now;
      fprintf(stderr, "[m92] t %.1f s: published %zu/%zu, front %u frame %u, lock %u, locks %llu, pad reads %llu (pad %03x), picture reads %llu, register reads %llu, torn %llu, SH2 ROM reads %llu (+%llu effects), 68000 ROM reads %llu (+%llu vectors)\n",
        t / 1e6, pi, pics.size(), front, frontFrame, lock, (unsigned long long)nLock, (unsigned long long)nPad, pad,
        (unsigned long long)nPic, (unsigned long long)nReg, (unsigned long long)nTorn, (unsigned long long)nShRom, (unsigned long long)nFx,
        (unsigned long long)nMdRom, (unsigned long long)nMdVec);
    }
  }

  //a read: true when the window answers it (off = the byte offset in bank 26); events as the window's
  auto read(u32 b, u32 off, bool sh2, u64 now, u16& v) -> bool {
    if(!loaded) load();
    advance(now);
    if(b != Bank) {
      if(on) {
        if(sh2 && b >= 9 && b <= 14) nFx++;        //(the effects' file, read by the slave while one plays: expected, docs/08)
        else if(sh2) { if(nShRom++ < 16 || (nShRom & (nShRom - 1)) == 0) fprintf(stderr, "[m92 TRAP] (x%llu) an SH2 read the cart (bank %u +0x%05x) while the core runs: its code must be in SDRAM - on the cart the mapper takes a PSRAM chip from the core\n", (unsigned long long)nShRom, b, off); }
        else if(b == 0 && off < 0x1000) nMdVec++;     //(the 68000's jump table and handlers' stubs: few, expected)
        else if(nMdRom++ < 16) fprintf(stderr, "[m92 TRAP] the 68000 read the cart (bank %u +0x%05x) while the core runs\n", b, off);
      }
      return false;
    }
    if(off == 0x40080 && armed && !on && live) { on = true; t0 = now; nextUs = now; fprintf(stderr, "[m92] the core started (board 0x%02x, DIP 0x%06x)\n", board, dip); }
    if(off == 0x40080 && armed && !on) { on = true; t0 = now; fprintf(stderr, "[m92] the core started (board 0x%02x, DIP 0x%06x)\n", board, dip); }
    if((off & 0x7ff80) == 0x40100) { lock = (off >> 1) & 3; nLock++; }
    if(fit8 && on && (off & 0x7fff8) == 0x40180) {
      u32 k = (off >> 1) & 3;
      if(k == 0 && !paused) { paused = true; pausedAt = now; }
      if(k == 1 && paused) { paused = false; t0 += now - pausedAt; nextUs = now; }
      if(k == 2 && live) { nReset++; recR(); hReset(); front = 3; frontFrame = 0; frames = 0; target = 0; frameNo = 0; nextUs = now; fprintf(stderr, "[m92] the core reset (%llu)\n", (unsigned long long)nReset); }
      else if(k == 2) {   //(the core reset: the writer starts again - no picture, the frames from 0 - and the recording)
        nReset++; t0 = now; pi = 0; si = 0; ri = 0; memset(gram, 0, sizeof gram); front = 3; frontFrame = 0; frames = 0; target = 0;
        fprintf(stderr, "[m92] the core reset (%llu)\n", (unsigned long long)nReset);
      }
    }
    if(fit8 && (off & 0x70000) == 0x50000) pokeA = (off >> 1) & 0x7fff;
    if(fit8 && (off & 0x7f800) == 0x4C000) {
      u32 v = (off >> 1) & 0x3ff; nPoke++;
      u32 a = 0xe0000 + pokeA * 2 + ((v >> 8) == 2 ? 1 : 0);
      gram[a & 0xffff] = (u8)v;
      if(live) { if((v >> 8) == 3) { recP(a & ~1u, (u8)v); recP(a | 1u, (u8)v); hPoke(a & ~1u, (u8)v); hPoke(a | 1u, (u8)v); } else { recP(a, (u8)v); hPoke(a, (u8)v); } }
      if(lastPoke != (a << 8 | (v & 0xff)) || (nPoke & 1023) == 0) {
        lastPoke = a << 8 | (v & 0xff);
        if(trace) fprintf(stderr, "[m92] poke 0x%05x = 0x%02x (%llu pokes)\n", a, v & 0xff, (unsigned long long)nPoke);
      }
    }
    if(fit8 && (off & 0x78000) == 0x70000) { nPad2++; pad2 = (u16)((off >> 1) & 0xfff); }
    if((off & 0x78000) == 0x60000) { pad = (u16)((off >> 1) & 0xfff); nPad++; }
    if(!armed) return false;
    if(off < 0x40000) {
      u32 l = lock == 3 ? 2 : lock;
      if(on && l == target && pi < pics.size()) {
        if(nTorn++ < 16) fprintf(stderr, "[m92 TRAP] a read of picture buffer %u while the writer writes it (front %u, frame %u): the console locked a picture the core had taken back\n", l, front, frontFrame);
      }
      u32 w = off >> 1;
      if(w < 0x100) v = buf[l][w];                         //the palette
      else if(w < 0x200) v = buf[l][0x100 + (w & 0xff)];   //the info (words 0-3)
      else v = w < buf[l].size() ? buf[l][w] : 0;          //the image
      nPic++;
      return true;
    }
    if((off & 0x7ff00) == 0x40000) {
      nReg++;
      switch((off >> 1) & 15) {
      case 0: v = frontFrame; break;
      case 1: v = (u16)front; break;
      case 2: v = frames; break;
      case 3: v = (u16)swp; break;
      case 4: v = 0x4D39; break;
      case 5: v = 0; break;
      case 6: v = live ? version : fit >= 17 ? 0x010A : fit >= 16 ? 0x0109 : fit >= 10 ? 0x0103 : fit >= 9 ? 0x0102 : fit8 ? 0x0101 : 0x0100; break;
      case 7: v = (u16)((paused ? 4 : 0) | (armed ? 2 : 0) | (on ? 1 : 0)); break;
      case 8: v = live ? (u16)(hPeek(0xe0000 + pokeA * 2) | hPeek(0xe0000 + pokeA * 2 + 1) << 8) : (u16)(gram[pokeA * 2] | gram[pokeA * 2 + 1] << 8); nPeek++;   //(the peek: the RAM model, even byte low)
        if(trace && (nPeek <= 8 || (nPeek & (nPeek - 1)) == 0)) fprintf(stderr, "[m92] peek 0x%05x = 0x%04x (%llu peeks)\n", 0xe0000 + pokeA * 2, v, (unsigned long long)nPeek);
        break;
      case 9: v = 0; break;
      case 10: case 11: case 12: v = 0; break;   //(fit 10: GA22's counts - columns drawn, from its cache, lines short; the
                                                 // replay has no GA22, so 0: the 32X's FULL line shows G0 H0 Q0 here)
      default: v = 0;
      }
      if(live && (off & 0x20)) { v = fxBusy > 0 ? 1 : 0; if(fxBusy > 0) fxBusy--; }   //(core 0x0218 / 0x0209: register 16, the effects buffer filling)
      return true;
    }
    if(live && (off & 0x7e000) == 0x44000) { fxLo = (off >> 1) & 0xfff; return true; }
    if(live && (off & 0x7e000) == 0x46000) {   //(the fill: 512 words of PSRAM chip 0 from the cart's word {hi, lo})
      u32 w = ((off >> 1) & 0x3ff) << 12 | fxLo;
      for(u32 i = 0; i < 512; i++) fxbuf[i] = wordFn ? wordFn(wordCtx, w + i) : 0;
      fxBusy = 2; nFill++; return true;
    }
    if(live && (off & 0x7f800) == 0x48000) { v = fxbuf[(off >> 1) & 511]; return true; }
    if((off & 0x7fc00) == 0x4E000) { v = slog[(off >> 1) & 511]; return true; }
    return false;
  }

  //a write: the load port's words (the memory takes them too, as on the cart: false)
  auto write(u32 b, u32 off, u16 data, u64 now) -> bool {
    if(!loaded) load();
    advance(now);
    if(b != Bank) {
      //(MD+'s registers, bank 0 + 0x3F7F0-: krikzz's mdp.sv takes those writes; with W off map_ssf writes no memory)
      //(bank 31 is the EverDrive's battery RAM - its own chip, BRM, not the PSRAM the core has: the save, docs/11)
      if(b == 31) { if(on && (nSave++ & 255) == 0 && trace) fprintf(stderr, "[m92] a save write to bank 31 +0x%05x\n", off); return false; }
      if(on && !(b == 0 && off >= 0x3f7f0) && nRomWr++ < 16) fprintf(stderr, "[m92 TRAP] a write to the cart (bank %u +0x%05x) while the core runs: its PSRAM is the core's ROMs\n", b, off);
      return false;
    }
    if((off & 0x7fc00) == 0x41000) {
      if(!(off & 2)) keyHi = data;
      else {
        u32 n = (off >> 2) & 0xff;
        if(n == 0xff) { armed = ((u32)keyHi << 16 | data) == 0x4D39324B; fprintf(stderr, "[m92] the key: %s\n", armed ? "'M92K', armed" : "wrong");
          if(armed && liveLoad()) liveStart(); }
        if(n == 0) board = data & 0x1ff;
        if(n == 2 && fit >= 9) { top = data > 16 ? 16 : data; fprintf(stderr, "[m92] the picture's first line: %u\n", top); }
        if(n == 1) { dip = (u32)(keyHi & 0xff) << 16 | data; if(on) fprintf(stderr, "[m92] the DIP switches: 0x%06x\n", dip); }
      }
    }
    return false;
  }

  auto report() -> void {
    if(!loaded) return;
    if(rec) fflush(rec);
    if(live) fprintf(stderr, "[m92] LIVE end: %llu frames, %llu sound commands, %llu effects fills, fixed palette %llu, packed %llu\n", (unsigned long long)nFrames, (unsigned long long)nCmd, (unsigned long long)nFill, (unsigned long long)nFixed, (unsigned long long)nPacked);
    fprintf(stderr, "[m92] fit %d: pokes %llu, player 2 reads %llu, resets %llu, the first line %u, save writes to bank 31 %llu\n", fit, (unsigned long long)nPoke, (unsigned long long)nPad2, (unsigned long long)nReset, top, (unsigned long long)nSave);
    fprintf(stderr, "[m92] end: published %zu of %zu pictures, locks %llu, pad reads %llu, picture reads %llu, torn %llu, SH2 ROM reads %llu (+%llu effects), 68000 ROM reads %llu (+%llu vectors), ROM writes %llu\n",
      pi, pics.size(), (unsigned long long)nLock, (unsigned long long)nPad, (unsigned long long)nPic, (unsigned long long)nTorn,
      (unsigned long long)nShRom, (unsigned long long)nFx, (unsigned long long)nMdRom, (unsigned long long)nMdVec, (unsigned long long)nRomWr);
  }
};
