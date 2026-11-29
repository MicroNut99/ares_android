auto VDP::FIFO::tick() -> void {
  for(auto& slot : slots)
    if(!slot.empty() && slot.latency > 0)
      slot.latency--;
}

auto VDP::FIFO::advance() -> void {
  if(vdp.command.pending && vdp.dma.mode == 2) {
    if(slots[0].target == 1)
      vdp.dma.data = slots[0].data;
    else
      vdp.dma.data = slots[1].data; // fill data taken from next fifo slot (late fetch)
    vdp.dma.read = 1;
    vdp.dma.wait = 0; // start pending DMA if necessary
  }

  swap(slots[0], slots[1]);
  swap(slots[1], slots[2]);
  swap(slots[2], slots[3]);
}

auto VDP::FIFO::run() -> bool {
  if(empty()) return false;
  if(slots[0].latency > 0) return false;
  if(vdp.dma.active && vdp.dma.preload > 0) return false;

  if(slots[0].target == 1 && vdp.vram.mode == 0) {
    if(slots[0].lower) {
      slots[0].lower = 0;
      vdp.vram.writeByte(slots[0].address ^ 1, slots[0].data.byte(0));
      return true;
    }
    if(slots[0].upper) {
      slots[0].upper = 0;
      vdp.vram.writeByte(slots[0].address, slots[0].data.byte(1));
      { //(DIAG, Sapphire docs/102: ARES_VRAMRATE=<from>:<to> - VRAM words written a frame, in the picture's lines and in the blank's)
        static s64 lo = -2, hi = -1, lf = -1; static u32 na = 0, nb = 0, l0 = 999, l1 = 0;
        if(lo == -2) { lo = -1; if(auto e = getenv("ARES_VRAMRATE")) { lo = atoll(e); auto c = strchr(e, ':'); hi = c ? atoll(c + 1) : lo; } }
        const s64 fr = (s64)vdp.diagFrames;
        if(lo >= 0 && fr >= lo && fr <= hi) {
          if(fr != lf) { if(lf >= 0) fprintf(stderr, "vramrate f %lld active %u blank %u lines %u-%u\n", (long long)lf, na, nb, l0, l1); lf = fr; na = nb = 0; l0 = 999; l1 = 0; }
          const u32 ln = (u32)vdp.vcounter(); if(ln < 224) na++; else nb++; if(ln < l0) l0 = ln; if(ln > l1) l1 = ln;
          { static u32 ab[64]; ab[(slots[0].address >> 10) & 63]++; if(fr == hi && ln == 223) { static int done; if(!done) { done = 1;
            for(int i = 0; i < 64; i++) if(ab[i]) fprintf(stderr, "vramarea %05x %u\n", i << 10, ab[i]); } } }
        } }
      return advance(), true;
    }
  }

  // If the target is VRAM read, there is assumed to be no effect.
  // However, fifo timing must account for VRAM byte access (as above).
  if(slots[0].target == 0 && vdp.vram.mode == 0) {
    debug(unusual, "[VDP::FIFO] write target = 0 (VRAM read)");
    if(slots[0].lower) {
      slots[0].lower = 0;
      // null action
      return true;
    }
    if(slots[0].upper) {
      slots[0].upper = 0;
      // null action
      return advance(), true;
    }
  }

  { //(DIAG, Sapphire docs/83: ARES_GENLOG=<from>:<to> - every CRAM / VSRAM write and each line's VRAM writes in those frames)
    static s64 lo = -2, hi = -1; if(lo == -2) { lo = -1; if(auto e = getenv("ARES_GENLOG")) { lo = atoll(e); auto c = strchr(e, ':'); hi = c ? atoll(c + 1) : lo; } }
    const s64 fr = (s64)vdp.diagFrames;
    if(lo >= 0 && fr >= lo && fr <= hi) {
      static s64 lf = -1; static u32 ll = 999, nv = 0, va = 0;
      const u32 ln = (u32)vdp.vcounter();
      if(slots[0].target == 1) { if(fr != lf || ln != ll) { if(nv) fprintf(stderr, "gen f %lld l %u vram %u from %05x\n", (long long)lf, ll, nv, va); nv = 0; va = (u32)slots[0].address; lf = fr; ll = ln; } nv++; }
      else if(slots[0].target == 3 || slots[0].target == 5) fprintf(stderr, "gen f %lld l %u h %u %s %02x = %03x\n", (long long)fr, ln, (u32)vdp.hcounter(), slots[0].target == 3 ? "cram" : "vsram", (u32)(slots[0].address >> 1), (u32)slots[0].data);
    } }
  if(slots[0].target == 1 && vdp.vram.mode == 1)
    vdp.vram.writeByte(slots[0].address | 1, slots[0].data.byte(0));
  else if(slots[0].target == 3)
    vdp.cram.write(slots[0].address >> 1, slots[0].data);
  else if(slots[0].target == 5) {
    //(DIAG, Sapphire CD32X docs/35: ARES_VSRAM_LOG=<from frame> prints VSRAM 0's writes with the line they land on)
    static s64 from = getenv("ARES_VSRAM_LOG") ? atoll(getenv("ARES_VSRAM_LOG")) : -1;
    if(from >= 0 && (slots[0].address >> 1) == 0 && (s64)vdp.diagFrames >= from)
      fprintf(stderr, "vsram0 frame %llu line %u = %03x\n", (unsigned long long)vdp.diagFrames, (u32)vdp.vcounter(), (u32)(slots[0].data & 0x3ff));
    vdp.vsram.write(slots[0].address >> 1, slots[0].data);
  }
  else
    debug(unusual, "[VDP::FIFO] write target = 0x", hex(slots[0].target));

  slots[0].lower = 0;
  slots[0].upper = 0;
  return advance(), true;
}

auto VDP::FIFO::write(n4 target, n17 address, n16 data) -> void {
  if(full()) {
    bus.acquire(Bus::VDPFIFO);
    while(full()) {
      if(cpu.active()) cpu.wait(1);
      if(apu.active()) apu.step(1);
    }
    bus.release(Bus::VDPFIFO);
  }

  for(auto& slot : slots) {
    if(slot.empty()) {
      slot.target  = target;
      slot.address = address;
      slot.data    = data;
      slot.upper   = 1;
      slot.lower   = 1;
      slot.latency = 2;
      return;
    }
  }
}

auto VDP::FIFO::power(bool reset) -> void {
  slots[0] = {};
  slots[1] = {};
  slots[2] = {};
  slots[3] = {};
}
