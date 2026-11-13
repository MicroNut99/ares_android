extern "C" void aresWatchDump() __attribute__((weak));   //DIAG (Sapphire docs/58): md/m32x/bus-internal.cpp, ARES_WATCH
auto SH2::exceptionHandler() -> void {
  if(!exceptions) return;
  if(inDelaySlot()) { cyclesUntilRecompilerExit = 0; return; }

  if(exceptions & ResetCold) {
    exceptions &= ~ResetCold;
    PC = busReadLong(0x00 * 4) + 4;
    SP = busReadLong(0x01 * 4);
  }

  if(exceptions & ResetWarm) {
    exceptions &= ~ResetWarm;
    PC = busReadLong(0x02 * 4) + 4;
    SP = busReadLong(0x03 * 4);
  }

  if(Accuracy::AddressErrors || addressErrors) {
    if(exceptions & AddressErrorCPU) {
      exceptions &= ~AddressErrorCPU;
      addressErrorCPU();
    }

    if(exceptions & AddressErrorDMA) {
      exceptions &= ~AddressErrorDMA;
      addressErrorDMA();
    }
  }
}

auto SH2::push(u32 data) -> void {
  SP -= 4;
  writeLong(SP, data);
}

auto SH2::interrupt(u8 level, u8 vector) -> void {
  push(SR);
  push(PC - 4);
  jump(readLong(VBR + vector * 4) + 4);
  SR.I = level;
}

auto SH2::addressErrorCPU() -> void {
  static constexpr u8 vector = 0x09;
  SP &= ~3;  //not accurate; but prevents infinite recursion
  push(SR);
  push(PC - 4);
  jump(readLong(VBR + vector * 4) + 4);
}

auto SH2::addressErrorDMA() -> void {
  static constexpr u8 vector = 0x0a;
  SP &= ~3;  //not accurate; but prevents infinite recursion
  push(SR);
  push(PC - 4);
  jump(readLong(VBR + vector * 4) + 4);
}

auto SH2::illegalInstruction() -> void {
  if(inDelaySlot()) return illegalSlotInstruction();
  debug(unusual, "[SH2] illegal instruction: 0x", hex(busReadWord(PC - 4), 4L), " @ 0x", hex(PC - 4));
  if(getenv("ARES_PC")) fprintf(stderr, "[SH2] illegal instruction at %08x: PR %08x  R15 %08x  R0 %08x R1 %08x R2 %08x R3 %08x\n", (u32)(PC - 4), (u32)PR, (u32)R[15], (u32)R[0], (u32)R[1], (u32)R[2], (u32)R[3]);   //DIAG (Sapphire docs/58)
  if(getenv("ARES_PC") && aresWatchDump) aresWatchDump();   //DIAG: the watched writes (md/m32x/bus-internal.cpp)
  static constexpr u8 vector = 0x04;
  push(SR);
  push(PC - 4);
  jump(readLong(VBR + vector * 4) + 4);
}

auto SH2::illegalSlotInstruction() -> void {
  debug(unusual, "[SH2] illegal slot instruction: 0x", hex(busReadWord(PC - 4), 4L));
  static constexpr u8 vector = 0x06;
  push(SR);
  push(PPC - 4);
  jump(readLong(VBR + vector * 4) + 4);
}
