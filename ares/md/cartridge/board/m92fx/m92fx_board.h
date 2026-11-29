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
//  M92_FIT=7           the fit 7 core (version 0x0100: none of fit 8's pause, reset, pokes, player 2); default fit 8
//Fit 8 (version 0x0101, docs/08): + 0x40180 / + 0x40182 paused / running (the replay stands still), + 0x40184 the core
//reset (the replay from its start), + 0x50000 + (a << 1) / + 0x4C000 + (v << 1) a poke (counted, the last shown), + 0x70000
//+ (b << 1) player 2's inputs (counted)
//The cart bus side (bank 26, wherever it is mapped; byte offsets in the bank):
//  + 0x00000-0x3FFFF  the locked picture's buffer: + 0 the palette, + 0x200 the info, + 0x400 the frame buffer's image
//  + 0x40000-0x4001F  the registers: front_frame, front, frames, the sound log's pointer, ID 0x4D39, lost, 0x0100, state
//  + 0x40080 (read) start, + 0x40100 + 2b (read) lock b, + 0x41000 the load port (word 0 the board, 1 the DIP switches,
//  0xFF the key 'M92K'), + 0x4E000 the sound log {frame bits 7-0, command}, + 0x60000 + (b << 1) (read) the inputs b
//(no #include here: board.cpp includes this inside namespace ares::MegaDrive - the standard headers are already in)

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
  bool fit8 = !(getenv("M92_FIT") && atoi(getenv("M92_FIT")) == 7), paused = false;
  u64 pausedAt = 0, nPoke = 0, nPad2 = 0, nReset = 0; u32 pokeA = 0, lastPoke = 0;
  bool trace = getenv("M92_TRACE") != nullptr;

  auto load() -> void {
    loaded = true;
    for(auto& b : buf) b.assign(0x200 + 0x100 + 40960, 0);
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
    u64 t = now > t0 ? now - t0 : 0;
    while(pi < pics.size() && pics[pi].us <= t) publish(pics[pi++]);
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
    if(off == 0x40080 && armed && !on) { on = true; t0 = now; fprintf(stderr, "[m92] the core started (board 0x%02x, DIP 0x%06x)\n", board, dip); }
    if((off & 0x7ff80) == 0x40100) { lock = (off >> 1) & 3; nLock++; }
    if(fit8 && on && (off & 0x7fff8) == 0x40180) {
      u32 k = (off >> 1) & 3;
      if(k == 0 && !paused) { paused = true; pausedAt = now; }
      if(k == 1 && paused) { paused = false; t0 += now - pausedAt; }
      if(k == 2) {   //(the core reset: the writer starts again - no picture, the frames from 0 - and the recording)
        nReset++; t0 = now; pi = 0; si = 0; front = 3; frontFrame = 0; frames = 0; target = 0;
        fprintf(stderr, "[m92] the core reset (%llu)\n", (unsigned long long)nReset);
      }
    }
    if(fit8 && (off & 0x70000) == 0x50000) pokeA = (off >> 1) & 0x7fff;
    if(fit8 && (off & 0x7f800) == 0x4C000) {
      u32 v = (off >> 1) & 0x3ff; nPoke++;
      u32 a = 0xe0000 + pokeA * 2 + ((v >> 8) == 2 ? 1 : 0);
      if(lastPoke != (a << 8 | (v & 0xff)) || (nPoke & 1023) == 0) {
        lastPoke = a << 8 | (v & 0xff);
        if(trace) fprintf(stderr, "[m92] poke 0x%05x = 0x%02x (%llu pokes)\n", a, v & 0xff, (unsigned long long)nPoke);
      }
    }
    if(fit8 && (off & 0x78000) == 0x70000) nPad2++;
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
      case 6: v = fit8 ? 0x0101 : 0x0100; break;
      case 7: v = (u16)((paused ? 4 : 0) | (armed ? 2 : 0) | (on ? 1 : 0)); break;
      case 8: v = 0xffff; break;   //(the peek: the replay has no game RAM - 0xFFFF matches no cheat's value)
      case 9: v = 0; break;
      default: v = 0;
      }
      return true;
    }
    if((off & 0x7fc00) == 0x4E000) { v = slog[(off >> 1) & 511]; return true; }
    return false;
  }

  //a write: the load port's words (the memory takes them too, as on the cart: false)
  auto write(u32 b, u32 off, u16 data, u64 now) -> bool {
    if(!loaded) load();
    advance(now);
    if(b != Bank) {
      //(MD+'s registers, bank 0 + 0x3F7F0-: krikzz's mdp.sv takes those writes; with W off map_ssf writes no memory)
      if(on && !(b == 0 && off >= 0x3f7f0) && nRomWr++ < 16) fprintf(stderr, "[m92 TRAP] a write to the cart (bank %u +0x%05x) while the core runs: its PSRAM is the core's ROMs\n", b, off);
      return false;
    }
    if((off & 0x7fc00) == 0x41000) {
      if(!(off & 2)) keyHi = data;
      else {
        u32 n = (off >> 2) & 0xff;
        if(n == 0xff) { armed = ((u32)keyHi << 16 | data) == 0x4D39324B; fprintf(stderr, "[m92] the key: %s\n", armed ? "'M92K', armed" : "wrong"); }
        if(n == 0) board = data & 0x1ff;
        if(n == 1) { dip = (u32)(keyHi & 0xff) << 16 | data; if(on) fprintf(stderr, "[m92] the DIP switches: 0x%06x\n", dip); }
      }
    }
    return false;
  }

  auto report() -> void {
    if(!loaded) return;
    fprintf(stderr, "[m92] fit 8: pokes %llu, player 2 reads %llu, resets %llu\n", (unsigned long long)nPoke, (unsigned long long)nPad2, (unsigned long long)nReset);
    fprintf(stderr, "[m92] end: published %zu of %zu pictures, locks %llu, pad reads %llu, picture reads %llu, torn %llu, SH2 ROM reads %llu (+%llu effects), 68000 ROM reads %llu (+%llu vectors), ROM writes %llu\n",
      pi, pics.size(), (unsigned long long)nLock, (unsigned long long)nPad, (unsigned long long)nPic, (unsigned long long)nTorn,
      (unsigned long long)nShRom, (unsigned long long)nFx, (unsigned long long)nMdRom, (unsigned long long)nMdVec, (unsigned long long)nRomWr);
  }
};
