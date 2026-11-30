//Mega 32X

struct M32X {
  Node::Object node;
  Memory::Readable<n16> vectors;
  Memory::Writable<n16> sdram;

  struct Debugger {
    //debugger.cpp
    auto load(Node::Object) -> void;

    struct Memory {
      Node::Debugger::Memory sdram;
    } memory;
  } debugger;

  struct SH7604 : SH2, Thread {
    Node::Object node;
    Memory::Readable<n16> bootROM;

    struct Debugger {
      maybe<SH7604&> self;

      //debugger.cpp
      auto load(Node::Object) -> void;
      auto instruction(u16 opcode) -> void;
      auto interrupt(string_view) -> void;

      struct Tracer {
        Node::Debugger::Tracer::Instruction instruction;
        Node::Debugger::Tracer::Notification interrupt;
      } tracer;
    } debugger;

    //sh.cpp
    auto load(Node::Object, string name, string bootROM) -> void;
    auto unload() -> void;

    auto main() -> void;
    auto instructionPrologue(u16 instruction) -> void override;
    auto step(u32 clocks) -> void override;
    auto internalStep(u32 clocks) -> void;
    auto clockNow() -> u64 override;
    auto clockWait(u32 clocks) -> void override { internalStep(clocks); }
  auto power(bool reset) -> void;
    auto restart() -> void;
    auto syncAll(bool force = false) -> void;
    auto syncOtherSh2(bool force = false) -> void;
    auto syncM68k(bool force = false) -> void;

    auto busReadByte(u32 address) -> u32 override;
    auto busReadWord(u32 address) -> u32 override;
    auto busReadLong(u32 address) -> u32 override;
    auto busWriteByte(u32 address, u32 data) -> void override;
    auto busWriteWord(u32 address, u32 data) -> void override;
    auto busWriteLong(u32 address, u32 data) -> void override;
    auto lineFillCost(u32 address) -> u32 override;

    //cd32x-timing: this SH2's share of the shared bus lately
    u64 uStart = 0, uBusy = 0, uCount = 0, uHold = 0;
    u64 total = 0;        //clocks stepped since power-on (monotonic; the scheduler rebases clock())
    u32 util256 = 0;      //busy fraction x 256
    u32 tenure16 = 16;    //mean bus tenure x 16
    u32 utilHold256 = 0;  //the share of the time in its own bus tenures, waits left out, x 256 (cont=3)
    u64 lastBusEnd = 0;   //when its last bus access ended, in clocks (cont=3)
    u32 gapAvg16 = 0;     //x16, cont=3: the clocks between its accesses, averaged (a hammering loop: about 0)
    u32 frac16 = 0;       //the sixteenths of a clock charged but not stepped yet
    u8 longHalf = 0;      //1 / 2: the first / second half of a 32-bit access is on the bus

    //serialization.cpp
    auto serialize(serializer&) -> void;

    struct IRQ {
      struct Source {
        n1 enable;
        n1 active;
      };
      Source pwm;   // 6
      Source cmd;   // 8
      Source hint;  //10
      Source vint;  //12
      Source vres;  //14
    } irq;

    s32 cyclesUntilSh2Sync = 0;
    s32 cyclesUntilM68kSync = 0;
    s32 minCyclesBetweenSh2Syncs = 0;
    s32 minCyclesBetweenM68kSyncs = 0;
  };

  struct VDP {
    maybe<M32X&> self;
    Memory::Writable<n16> dram;
    Memory::Writable<n16> cram;
    std::span<n16> fbram;  //VDP-side active DRAM bank
    std::span<n16> bbram;  //CPU-side active DRAM bank

    struct Debugger {
      //debugger.cpp
      auto load(Node::Object) -> void;

      struct Memory {
        Node::Debugger::Memory dram;
        Node::Debugger::Memory cram;
      } memory;
    } debugger;

    //vdp.cpp
    auto load(Node::Object) -> void;
    auto unload() -> void;
    auto power(bool reset) -> void;

    auto scanline(u32 pixels[1280], u32 y) -> void;
    auto scanlineMode1(u32 pixels[1280], u32 y) -> void;
    auto scanlineMode2(u32 pixels[1280], u32 y) -> void;
    auto scanlineMode3(u32 pixels[1280], u32 y) -> void;
    auto plot(u32* output, u16 color) -> void;
    auto fill() -> void;
    auto selectFramebuffer(n1 active) -> void;
    auto framebufferEngaged() -> bool;
    auto paletteEngaged() -> bool;

    //serialization.cpp
    auto serialize(serializer&) -> void;

    n2  mode;      //0 = blank, 1 = packed, 2 = direct, 3 = RLE
    n1  lines;     //0 = 224, 1 = 240
    n1  priority;  //0 = MD, 1 = 32X
    n1  dotshift;
    n8  autofillLength;
    n16 autofillAddress;
    n16 autofillData;
    n1  framebufferAccess;
    n1  framebufferActive;
    n1  framebufferSelect;
    int framebufferWait;
    n1  hblank;
    n1  vblank;

    struct Latch {
      n2 mode;
      n1 lines;
      n1 priority;
      n1 dotshift;
    } latch;
  };

  struct PWM : Thread {
    Node::Audio::Stream stream;
    nall::DSP::IIR::DCRemoval dcfilter_l, dcfilter_r;

    //pwm.cpp
    auto load(Node::Object) -> void;
    auto unload(Node::Object) -> void;
    auto main() -> void;
    auto step(u32 clocks) -> void;
    auto power(bool reset) -> void;
    auto updateFrequency() -> void;

    //serialization.cpp
    auto serialize(serializer&) -> void;

    struct FIFO {
      auto empty() const -> bool { return fifo.empty(); }
      auto full()  const -> bool { return fifo.full();  }
      auto flush()       -> void { return fifo.flush(); }

      auto read() -> i12 { return last = fifo.read(last); }
      auto write(i12 data) -> void {
        if(fifo.full()) read(); // purge oldest sample
        fifo.write(data);
      }

      queue<i12[3]> fifo;
      i12 last;
    } lfifo, rfifo;

    n2  lmode;
    n2  rmode;
    n1  mono;
    n1  dreqIRQ;
    n4  timer;
    n12 cycle;

    n32 periods;
    n32 counter;
    i12 lsample;
    i12 rsample;
    n16 lfifoLatch;
    n16 rfifoLatch;
    n16 mfifoLatch;
  };

  //m32x.cpp
  auto load(Node::Object) -> void;
  auto unload() -> void;
  auto save() -> void;

  auto commLog(u32 index, char who) -> void;
  auto power(bool reset) -> void;

  auto vblank(bool) -> void;
  auto hblank(bool) -> void;

  //bus-internal.cpp
  auto readInternal(n1 upper, n1 lower, n32 address, n16 data = 0) -> n16;
  auto writeInternal(n1 upper, n1 lower, n32 address, n16 data) -> void;

  //bus-external.cpp
  auto readExternal(n1 upper, n1 lower, n24 address, n16 data) -> n16;
  auto writeExternal(n1 upper, n1 lower, n24 address, n16 data) -> void;

  //io-internal.cpp
  auto readInternalIO(n1 upper, n1 lower, n29 address, n16 data) -> n16;
  auto writeInternalIO(n1 upper, n1 lower, n29 address, n16 data) -> void;

  //io-external.cpp
  auto readExternalIO(n1 upper, n1 lower, n24 address, n16 data) -> n16;
  auto writeExternalIO(n1 upper, n1 lower, n24 address, n16 data) -> void;

  //serialization.cpp
  auto serialize(serializer&) -> void;

  SH7604 shm;  //master
  SH7604 shs;  //slave
  VDP vdp;
  PWM pwm;

  struct IO {
    //$000070
    n32 vectorLevel4;

    //$a15000
    n1 adapterEnable;
    n1 adapterReset = 1;
    n1 resetEnable = 1;

    //$a15004
    n2 romBank;

    //$a1511a
    n1 cartridgeMode;

    //$4004
    n8 hperiod;
    n8 hcounter;

    n1 hintVblank;
  } io;

  struct DREQ {
    n1 vram;
    n1 dma;
    n1 active;

    n24 source;
    n24 target;
    n16 length;

    queue<n16[8]> fifo;
  } dreq;

  n16 communication[8];

  //CD32X timing work (ares_android, cd32x-timing): what the SH2s do to the 32X's memories, for
  //comparing a game's frame cost in ares with the console. Counted, not serialized.
  struct Stats {
    u64 cartRead = 0;      //16-bit SH2 reads of the cart (0x02 / 0x22 area)
    u64 winRead = 0;       //of them, reads a cart core's window answered (sh2Window())
    u64 fbRead = 0;        //16-bit SH2 frame buffer reads
    u64 fbWrite = 0;       //16-bit SH2 frame buffer writes / overwrites
    u64 sdramRead = 0;     //16-bit SH2 SDRAM bus reads (uncached reads and cache line fills)
    u64 sdramWrite = 0;    //16-bit SH2 SDRAM writes
    u64 swaps = 0;         //frame buffer swaps actually shown (a new 32X picture)
  } stats;

  //SH2 memory costs, in SH2 clocks x 16 (so a cost can be 7.6 clocks) per 16-bit access.  Upstream's
  //values are the defaults; the environment variable ARES_32X_TIMING replaces them ("console": the
  //values measured on the console with the CD32X timing probe, README-CD32X.md "Console timing").
  struct Timing {
    u32 cartRead = 6 * 16;
    u32 cartRead2 = 6 * 16;   //the second half of a 32-bit cart read
    u32 fbRead = 5 * 16;
    u32 fbWrite = 4 * 16;     //each frame buffer write, plus any FIFO stall
    u32 fifoDepth = 0;        //0: no FIFO model (upstream)
    u32 fifoDrain = 0;        //x16: SH2 clocks the VDP takes to retire one FIFO word
    u32 cgap = 2 * 16;        //x16, cont=3: an access within this many clocks of the last one is back to back
    u32 cmul = 16;            //x16, cont=3: the share of cont=1's wait a random-moment access gets
    u32 sdramRead = 0;        //an uncached 16-bit read (the first half of a 32-bit one)
    u32 sdramRead2 = 0;       //the second half of an uncached 32-bit read (one burst)
    u32 sdramWrite = 0;
    u32 insn = 0;             //extra SH2 clocks per 16 recompiled instructions (whole clocks)
    u32 io = 1 * 16;          //32X register read (upstream: 1)
    u32 ioWrite = 1 * 16;     //32X register write
    u32 vdpRead = 1 * 16;     //32X VDP register read (0x4100-0x41FF)
    u32 fill = 12 * 16;       //SDRAM cache line fill (burst), the whole line
    u32 cfill = 12 * 16;      //added to a line fill from elsewhere (cart: its 8 reads are charged too)
    u32 contention = 0;       //1: an SH2 waits half the other's tenure (20 Oct); 2: the whole tenure + hand-over (probe); 3: by the gap since its last access (29 Oct)
    u32 arb = 0;              //x16: clocks to hand the bus over to the other SH2
    u32 winRead = 0;          //x16: extra per 16-bit SH2 read of a cart core's window (sh2Window(); m92fx: console, 29 Nov 2026)
  u32 holdCart = 0;         //x16: how long a cart read holds the bus for the other SH2 (0: its cost)
    u32 holdSdram = 0;        //x16: the same for an uncached SDRAM read
    u32 holdWrite = 0;        //x16: the same for a write (SDRAM, frame buffer, registers)
    u32 vdpFill = 0;          //1: the VDP fill's busy time runs on the master's clock only (upstream: on both SH2s, so twice as fast)
    u32 vdpFillWord = 3 * 16; //x16: the fill's clocks per word (with vdpFill; upstream's 7 + 3 a word)
    u64 fifoEnd = 0;          //x16: the time the FIFO is empty
  } timing;
  auto loadTiming() -> void;
  //the frontend's choice (option "32X Timing": "console", "off" or a list as ARES_32X_TIMING takes it);
  //empty: the environment variable ARES_32X_TIMING decides (ares-headless)
  string timingMode;
  auto setTiming(string mode) -> void;
  auto sh2Now() -> u64;
  auto fbWriteCost() -> u32;
  auto busCharge(u32 clocks16, u32 hold16 = 0) -> void;
  auto busStall(M32X::SH7604& self, M32X::SH7604& other) -> u32;
  auto busAccount(M32X::SH7604& self, u32 hold16, u32 busy16) -> void;
};

extern M32X m32x;
