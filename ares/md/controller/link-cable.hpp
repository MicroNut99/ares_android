//A "system link" cable (D32XR, Zero Tolerance, OutRun 32X) between controller port 2 of two ares windows on one computer:
//D0-D3 straight through, TR (pin 9) of each to TH (pin 7) of the other. Desktop: Settings > Options > Link cable, ticked
//in both windows; headless: ARES_LINK=<name>:<1|2>. The first to plug in is console 1, the second console 2.
//
//The two share a small piece of memory: each writes what its port drives and its 68000's time there. An access of the
//port waits until the other's 68000 is not more than SLACK clocks behind, so the two run in step around every access
//(and freely while neither touches the port). When the other window stands still (paused, a menu open, closed) the cable
//counts as pulled after a fifth of a second; when it moves again the two clocks are lined up anew.
//Edges are immediate; two outputs on one line are counted (fights), not modelled. The serial (UART) mode is not modelled,
//nor the External interrupt on TH (D32XR's DOOM needs that one; OutRun 32X polls).
struct LinkCable {
  enum : s64 { SLACK = 64, LINE = 488, FAR = 256000 };   //FAR: two frames
  struct Side { std::atomic<u64> time; std::atomic<u32> lines; std::atomic<u32> pid; u32 pad[12]; };  //lines: d0-6 latch, d8-14 control
  struct Shared { Side side[2]; std::atomic<s64> delta; };        //delta: console 1's clock less console 2's

  auto plug(bool on) -> void;           //the desktop's setting
  auto environment() -> void;           //ARES_LINK
  auto side() const -> u32 { return active ? me + 1 : 0; }        //0 off, 1, 2
  auto connected() const -> bool { return active && shared->side[!me].pid && !detached; }

  auto step(u32 clocks) -> void {
    if(!active) return;
    clock += clocks;
    if(clock - published >= LINE) publish();
  }
  auto drive(n8 control, n8 latch) -> void;
  auto lines() -> n8;                   //what the cable puts on this port's pins

  std::atomic<bool> active{false};

private:
  auto open(string name, s32 want) -> bool;
  auto close() -> void;
  auto publish() -> void { published = clock; shared->side[me].time.store(clock, std::memory_order_release); }
  auto wait() -> void;
  auto align(u64 other) -> void { s64 d = (s64)(clock - other); shared->delta.store(me ? -d : d, std::memory_order_release); }

  Shared* shared = nullptr;
  u32 me = 0;
  s64 clock = 0, published = 0;
  std::atomic<bool> detached{true};
  u64 stillAt = ~0ull;
  u32 patience = 200;                   //ms
  u64 accesses = 0, waits = 0, fights = 0;
};
extern LinkCable linkCable;
