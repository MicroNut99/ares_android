//ARES_LINK=<file>:<1|2> - a "system link" cable between controller port 2 of two ares processes (D32XR, OutRun 32X):
//D0-D3 straight through, TR (pin 9) of each to TH (pin 7) of the other. The two share a memory-mapped file: each writes
//what its port drives and its 68000's time there. An access waits until the other's 68000 is not more than SLACK clocks
//behind, so the two run in step around every access (they run freely while neither touches the port). Several consoles'
//worth of physics is left out: edges are immediate, two outputs on one line are counted (fights), not modelled.
//Both processes must be started; one alone waits 20 s for the other, then goes on with the cable unplugged.
struct LinkCable {
  enum : u64 { SLACK = 64, LINE = 488 };
  struct Side { volatile u64 time; volatile u32 lines; volatile u32 state; volatile u32 pad[12]; };  //lines: d0-6 latch, d8-14 control

  Side* side = nullptr;
  u32 me = 0;
  u64 clock = 0, published = 0;
  bool dead = false;
  u64 accesses = 0, waits = 0, fights = 0;

  auto open() -> void;
  auto close() -> void;
  auto step(u32 clocks) -> void {
    if(!side) return;
    clock += clocks;
    if(clock - published >= LINE) publish();
  }
  auto publish() -> void { published = clock; __atomic_store_n(&side[me].time, clock, __ATOMIC_RELEASE); }
  auto drive(n8 control, n8 latch) -> void;
  auto lines() -> n8;     //what the cable puts on this port's pins
  auto wait() -> void;
};
extern LinkCable linkCable;
