//Sapphire CD32X's CPU in the cart, a stand-in (github.com/MicroNut99/Sapphire_CD32X docs/40). The real cart runs the
//game on its FPGA's HuC6280 and writes the FIFO of the video chips' writes (docs/20-24); ares has no model of that
//FPGA, so with ARES_HUCHOST=<huchost.so> (tools/m3_huchost.sh: the 32X runtime's own C as a library) the board runs
//the game itself from ARES_HUC_STATE=<DXS1 state>, its data track's sectors from ARES_HUC_TRACK=<image>, and writes
//the FIFO into a ring at cart 0x200000-0x3EFFFF (window 1, page 1), a picture at a time, up to ARES_HUC_LEAD (4)
//pictures past the count the SH2 writes to register 0xca. The cell store model (sapphire-cells.hpp) reads the same
//ring. The pad: the SH2 writes registers 0xcd (low byte) and 0xce (high byte) of the libretro mask, as it would the
//FPGA's pad register. Not the hardware: the FPGA is checked in its own simulations (fpga/huc).
#include <dlfcn.h>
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
  int (*psgFn)(const u16**) = nullptr;   //(docs/54: the frame's PSG register writes)
  u32 psgCount = 0;
  const u16* (*vramFn)() = nullptr;   //(DIAG: ARES_HUC_VCHECK)
  u16 vramAt[64][0x8000]; u32 vramPic[64];   //(the game's VRAM at the last 64 pictures, by picture)
  u32 samples = 0;            //(docs/44: PWM samples written to the ring at cart 0x3F0000, 32,768 of them; register 0xcc)
  static constexpr u32 PwmCycle = 1044;

  auto power() -> void {
    if(getenv("ARES_HUC_LOG")) fprintf(stderr, "huchost: power (had %u pictures)\n", pictures);
    on = false; produced = 0; pictures = 0; pad = 0; samples = 0;
    auto so = getenv("ARES_HUCHOST"); if(!so) return;
    void* h = dlopen(so, RTLD_NOW | RTLD_LOCAL);
    if(!h) { fprintf(stderr, "huchost: %s\n", dlerror()); return; }
    auto init = (int (*)(const char*, const char*))dlsym(h, "huchost_init");
    frameFn = (int (*)(u16, const u32**))dlsym(h, "huchost_frame");
    audioFn = (int (*)(const s16**))dlsym(h, "huchost_audio");
    psgFn = (int (*)(const u16**))dlsym(h, "huchost_psg"); psgCount = 0;
    if(!getenv("ARES_HUC_PSGRING")) psgFn = nullptr;
    vramFn = (const u16* (*)())dlsym(h, "huchost_vram");
    if(!init || !frameFn || !init(getenv("ARES_HUC_STATE"), getenv("ARES_HUC_TRACK"))) { fprintf(stderr, "huchost: not started\n"); return; }
    if(auto e = getenv("ARES_HUC_LEAD")) lead = atoi(e);
    on = true;
    fprintf(stderr, "huchost: on\n");
  }
  //pictures up to `want`: the game run a frame at a time, its entries into the ring (put(local, word))
  template<typename Put> auto produce(u32 want, Put put) -> void {
    while(on && pictures < want) {
      const u32* e = nullptr; int n = frameFn(pad, &e);
      if(auto w = getenv("ARES_PCM_RAW")) {   //DIAG (docs/54): the PCM capture's sample count at each game frame made (<file>.at, u32)
        static FILE* f; if(!f) { string nn = {w, ".at"}; f = fopen(nn, "wb"); }
        if(f) { u32 k = (u32)aresPcmRawSamples; fwrite(&k, 4, 1, f); }
      }
      if(psgFn) {   //(Sapphire docs/54, the BootCamp's TPSG) the PSG's register writes into the ring the 68000 reads for the Sub-CPU:
        //cart 0x07F000 (window 0) = 0x5450, + 2 the count of writes so far, from + 0x100 1,024 words (register << 8 | value)
        const u16* w = nullptr; int nw = psgFn(&w);
        for(int i = 0; i < nw; i++) { put(0x07f100 + (psgCount & 1023) * 2, w[i]); psgCount++; }
        put(0x07f000, 0x5450); put(0x07f002, (u16)psgCount);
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
        if(produced % Ring == 0 && getenv("ARES_HUC_LOG")) fprintf(stderr, "huchost: ring wrapped at picture %u\n", pictures);
        if((x >> 28) == 5) { if(vramFn && getenv("ARES_HUC_VCHECK")) { memory::copy(vramAt[pictures & 63], vramFn(), 0x10000); vramPic[pictures & 63] = pictures; } pictures++; if(getenv("ARES_HUC_LOG") && pictures % 300 == 0) fprintf(stderr, "huchost: %u pictures, %llu entries, pad %04x\n", pictures, (unsigned long long)produced, (unsigned)pad); }
      }
    }
  }
  auto write(u32 r, u32 v) -> bool {
    if(!on) return false;
    if(r == 0xcd) { padLow = v; if(getenv("ARES_HUC_LOG2")) fprintf(stderr, "huchost: w cd %02x\n", v); return true; }
    if(r == 0xce) { u16 p = (u16)(v << 8 | padLow); if(p != pad && getenv("ARES_HUC_LOG")) fprintf(stderr, "huchost: pad %04x at picture %u\n", p, pictures); pad = p; return true; }
    return false;
  }
};
