//Sapphire CD32X's CPU in the cart, a stand-in (github.com/MicroNut99/Sapphire_CD32X docs/40). The real cart runs the
//game on its FPGA's HuC6280 and writes the FIFO of the video chips' writes (docs/20-24); ares has no model of that
//FPGA, so with ARES_HUCHOST=<huchost.so> (tools/m3_huchost.sh: the 32X runtime's own C as a library) the board runs
//the game itself from ARES_HUC_STATE=<DXS1 state>, its data track's sectors from ARES_HUC_TRACK=<image>, and writes
//the FIFO into a ring at cart 0x200000-0x3EFFFF (window 1, page 1), a picture at a time, up to ARES_HUC_LEAD (4)
//pictures past the count the SH2 writes to register 0xca. The cell store model (sapphire-cells.hpp) reads the same
//ring. The pad: the SH2 writes registers 0xcd (low byte) and 0xce (high byte) of the libretro mask, as it would the
//FPGA's pad register. Not the hardware: the FPGA is checked in its own simulations (fpga/huc).
#if defined(_WIN32)   //(Windows: the same three calls on LoadLibrary / GetProcAddress)
  #if !defined(_WINDOWS_)
  extern "C" __declspec(dllimport) void* __stdcall LoadLibraryA(const char*);
  extern "C" __declspec(dllimport) void* __stdcall GetProcAddress(void*, const char*);
  #define HUC_HMODULE void*
  #else
  #define HUC_HMODULE HMODULE
  #endif
  #ifndef RTLD_NOW
    #define RTLD_NOW 0
    #define RTLD_LOCAL 0
  #endif
  static inline void* huc_dlopen(const char* f, int) { return (void*)LoadLibraryA(f); }
  static inline void* huc_dlsym(void* h, const char* n) { return (void*)GetProcAddress((HUC_HMODULE)h, n); }
  static inline const char* huc_dlerror() { return "LoadLibrary failed"; }
#else
  #include <dlfcn.h>
  #define huc_dlopen dlopen
  #define huc_dlsym dlsym
  #define huc_dlerror dlerror
#endif
extern "C" { extern u64 aresPcmRawSamples; }   //DIAG (docs/54: mcd/pcm.cpp)
struct SapphireHuc {
  static constexpr u32 Ring = 0x1f0000 / 4;   //(entries)
  bool on = false;
  u64 produced = 0;            //entries written
  u32 pictures = 0;            //pictures written
  u32 lead = 4;
  u16 pad = 0, padLow = 0;
  int (*frameFn)(u16, const u32**) = nullptr;
  int (*audioFn)(const s16**) = nullptr;
  u32 (*pcFn)() = nullptr; bool pcAbove = false; u32 pcLow = 0, pcAt = 0;   //(docs/60: the CPU's PC at each frame's end, for the board's trap)
  void (*pokeFn)(u32, u8) = nullptr; u32 pokeAt = 0;   //(docs/58)
  u8 (*peekFn)(u32) = nullptr;                          //(docs/63: the game's RAM read at pokeAt)
  u32 saveAt = 0;                                        //(docs/63: the save port's address, 0-2047)
  void (*warpFn)(int) = nullptr; u8 warpLives = 0;      //(docs/58: the stage select)
  int (*psgFn)(const u16**) = nullptr;   //(docs/54: the frame's PSG register writes)
  u32 psgCount = 0;
  u16 psgW[65536]; u16 psgN[1024]; u32 psgWw = 0, psgWr = 0, psgFw = 0, psgFr = 0;   //(docs/55: frames' PSG writes waiting for their vertical blank)
  bool psgNow = false; u32 psgVc = 0, psgHeld = 0;
  template<typename Put> auto psgRelease(u32 vcounter, Put put) -> void {
    if(vcounter >= psgVc) { psgVc = vcounter; return; }   //(not a new frame of the console's)
    psgVc = vcounter;
    u32 waiting = psgFw - psgFr;
    int n = waiting > 24 ? 2 : 1;                           //(far behind: two a blank, to come back)
    if(waiting > psgHeld) psgHeld = waiting;
    while(n-- && psgFr != psgFw) {
      for(u32 k = psgN[psgFr & 1023]; k; k--) { put(0x07f100 + (psgCount & 1023) * 2, psgW[psgWr++ & 65535]); psgCount++; }
      psgFr++;
      if(auto w = getenv("ARES_PCM_RAW")) { static FILE* f; if(!f) { string nn = {w, ".at"}; f = fopen(nn, "wb"); } if(f) { u32 k = (u32)aresPcmRawSamples; fwrite(&k, 4, 1, f); } }   //DIAG
      put(0x07f000, 0x5450); put(0x07f002, (u16)psgCount);
    }
  }
  //(Sapphire docs/55, ARES_HUC_PACE=1) the game at its own rate: a frame made a vertical blank at most, up to what the SH2 allows
  //(want) - not all of them at once when the SH2 asks, which no cart would do and which chops the sound
  bool pace = false; u32 want = 0, credit = 0, lastVc = 0, burst = 0;   //(burst: frames that had to be made at once for the SH2)
  const u16* (*vramFn)() = nullptr;   //(DIAG: ARES_HUC_VCHECK)
  u16 vramAt[64][0x8000]; u32 vramPic[64];   //(the game's VRAM at the last 64 pictures, by picture)
  u32 samples = 0;            //(docs/44: PWM samples written to the ring at cart 0x3F0000, 32,768 of them; register 0xcc)
  static constexpr u32 PwmCycle = 1044;

  auto power() -> void {
    if(getenv("ARES_HUC_LOG")) fprintf(stderr, "huchost: power (had %u pictures)\n", pictures);
    on = false; produced = 0; pictures = 0; pad = 0; samples = 0;
    auto so = getenv("ARES_HUCHOST"); if(!so) return;
    void* h = huc_dlopen(so, RTLD_NOW | RTLD_LOCAL);
    if(!h) { fprintf(stderr, "huchost: %s\n", huc_dlerror()); return; }
    auto init = (int (*)(const char*, const char*))huc_dlsym(h, "huchost_init");
    frameFn = (int (*)(u16, const u32**))huc_dlsym(h, "huchost_frame");
    pcFn = (u32 (*)())huc_dlsym(h, "huchost_pc"); pcAbove = false; pcLow = 0;
    audioFn = (int (*)(const s16**))huc_dlsym(h, "huchost_audio");
    psgFn = (int (*)(const u16**))huc_dlsym(h, "huchost_psg"); psgCount = 0;
    pokeFn = (void (*)(u32, u8))huc_dlsym(h, "huchost_poke");
    peekFn = (u8 (*)(u32))huc_dlsym(h, "huchost_peek");
    warpFn = (void (*)(int))huc_dlsym(h, "huchost_warp");
    if(!getenv("ARES_HUC_PSGRING")) psgFn = nullptr;
    psgNow = getenv("ARES_HUC_PSGRING") && getenv("ARES_HUC_PSGRING")[0] == '2'; psgWw = psgWr = psgFw = psgFr = 0; psgVc = 0;
    vramFn = (const u16* (*)())huc_dlsym(h, "huchost_vram");
    if(!init || !frameFn || !init(getenv("ARES_HUC_STATE"), getenv("ARES_HUC_TRACK"))) { fprintf(stderr, "huchost: not started\n"); return; }
    if(auto e = getenv("ARES_HUC_LEAD")) lead = atoi(e);
    pace = getenv("ARES_HUC_PACE") != nullptr; want = 0; credit = 0;
    on = true;
    fprintf(stderr, "huchost: on\n");
  }
  //pictures up to `want`: the game run a frame at a time, its entries into the ring (put(local, word))
  template<typename Put> auto produce(u32 want, Put put) -> void {
    while(on && pictures < want) {
      const u32* e = nullptr; int n = frameFn(pad, &e);
      if(pcFn) { u32 pc = pcFn() & 0xffff; if(pc >= 0x2000) pcAbove = true; else if(pcAbove) { pcLow++; pcAt = pc; } }   //(docs/60: below $2000 after having run above it)
      if(auto w = getenv("ARES_PCM_RAW"); w && (!psgFn || psgNow)) {   //DIAG (docs/54): the PCM capture's sample count at each game frame made (<file>.at, u32) - or, with the writes let in a frame a blank, at each frame let in (psgRelease)
        static FILE* f; if(!f) { string nn = {w, ".at"}; f = fopen(nn, "wb"); }
        if(f) { u32 k = (u32)aresPcmRawSamples; fwrite(&k, 4, 1, f); }
      }
      if(psgFn) {   //(Sapphire docs/54, the BootCamp's TPSG) the PSG's register writes for the ring the 68000 reads for the Sub-CPU:
        //cart 0x07F000 (window 0) = 0x5450, + 2 the count of writes so far, from + 0x100 1,024 words (register << 8 | value).
        //(docs/55) The cart's game runs at its own rate, so its writes reach the ring a frame's at a time, a frame apart. This
        //stand-in makes frames when the SH2 asks, several at once: each frame's writes are kept here and let into the ring one
        //frame a vertical blank (psgRelease, from the board's reads) - ARES_HUC_PSGRING=2: at once, as made
        const u16* w = nullptr; int nw = psgFn(&w);
        if(psgNow) { for(int i = 0; i < nw; i++) { put(0x07f100 + (psgCount & 1023) * 2, w[i]); psgCount++; } put(0x07f000, 0x5450); put(0x07f002, (u16)psgCount); }
        else if(psgFw - psgFr < 1000) { for(int i = 0; i < nw; i++) psgW[psgWw++ & 65535] = w[i]; psgN[psgFw++ & 1023] = (u16)nw; }
      }
      if(audioFn) {   //(docs/44) the frame's sound as the PWM's pulse widths, 1..cycle-1 about the middle
        const s16* a = nullptr; int na = audioFn(&a);
        if(auto w = getenv("ARES_HUC_WAV")) {   //DIAG (docs/48): the stand-in's sound in the game's time - raw s16, 22,044 Hz, and its count a frame (<w>.n, u16)
          static FILE *f, *fn; if(!f) { f = fopen(w, "wb"); string nn = {w, ".n"}; fn = fopen(nn, "wb"); }
          if(f) { fwrite(a, 2, na, f); u16 k = na; fwrite(&k, 2, 1, fn); }
        }
        for(int i = 0; i < na; i++) {
          s32 w = PwmCycle / 2 + (s32)a[i] * (s32)(PwmCycle / 2 - 2) / 32768;
          put(0x3f0000 + (samples & 0x7fff) * 2, (u16)w);
          samples++;
        }
      }
      for(int i = 0; i < n; i++) {
        u32 l = 0x200000 + (u32)(produced % Ring) * 4, x = e[i];
        put(l, (u16)((x & 0xff) << 8 | (x >> 8 & 0xff)));          //(little-endian, as the files the PC wrote)
        put(l + 2, (u16)((x >> 16 & 0xff) << 8 | (x >> 24 & 0xff)));
        produced++;
        if(pace && (x >> 28) == 5 && (pictures + 1) % 3000 == 0) fprintf(stderr, "huchost: %u game frames made, %u of them at once for the SH2\n", pictures + 1, burst);
        if(produced % Ring == 0 && getenv("ARES_HUC_LOG")) fprintf(stderr, "huchost: ring wrapped at picture %u\n", pictures);
        if((x >> 28) == 5) { if(vramFn && getenv("ARES_HUC_VCHECK")) { memory::copy(vramAt[pictures & 63], vramFn(), 0x10000); vramPic[pictures & 63] = pictures; } pictures++; if(getenv("ARES_HUC_LOG") && pictures % 300 == 0) fprintf(stderr, "huchost: %u pictures, %llu entries, pad %04x\n", pictures, (unsigned long long)produced, (unsigned)pad); }
      }
    }
  }
  auto write(u32 r, u32 v) -> bool {
    if(!on) return false;
    //(Sapphire docs/58: the options menu) the poke port into the cart CPU's RAM: 0xcf the address' low byte, 0xd0 its high
    //byte, 0xd1 the value - written at once (below 0x2000 the base RAM, from 0x2000 the CD RAM, as the recordings' pokes)
    if(r == 0xcf) { pokeAt = (pokeAt & 0xff00) | v; return true; }
    if(r == 0xd0) { pokeAt = (pokeAt & 0x00ff) | v << 8; return true; }
    if(r == 0xd1) { if(pokeFn) pokeFn(pokeAt, v); if(getenv("ARES_HUC_LOG")) fprintf(stderr, "huchost: poke %04x = %02x\n", pokeAt, v); return true; }
    //0xd2: a new game held to stage 1-5 (the stand-in resets its machine, presses RUN to the game's start and serves the
    //stage's own sectors - sapmhost.c huchost_warp; on the cart the engine's reset, feed and poke port)
    //(0xd3 first: the new game's lives, 0 the game's own)
    if(r == 0xd3) { warpLives = v; return true; }
    if(r == 0xd2) { if(warpFn) warpFn(v | warpLives << 8); if(getenv("ARES_HUC_LOG")) fprintf(stderr, "huchost: warp to stage %d, lives %d\n", v, warpLives); return true; }
    if(r == 0xcd) { padLow = v; if(getenv("ARES_HUC_LOG2")) fprintf(stderr, "huchost: w cd %02x\n", v); return true; }
    if(r == 0xce) { u16 p = (u16)(v << 8 | padLow); if(p != pad && getenv("ARES_HUC_LOG")) fprintf(stderr, "huchost: pad %04x at picture %u\n", p, pictures); pad = p; return true; }
    return false;
  }
};
