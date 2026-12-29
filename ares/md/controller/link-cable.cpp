LinkCable linkCable;

static auto linkProcess() -> u32 {
#if defined(PLATFORM_WINDOWS)
  return (u32)GetCurrentProcessId();
#else
  return (u32)getpid();
#endif
}

static auto linkAlive(u32 pid) -> bool {
#if defined(PLATFORM_WINDOWS)
  auto handle = OpenProcess(0x1000 /* QUERY_LIMITED_INFORMATION */, 0, pid);
  if(!handle) return false;
  unsigned long code = 0;
  bool alive = GetExitCodeProcess(handle, &code) && code == 259 /* STILL_ACTIVE */;
  CloseHandle(handle);
  return alive;
#else
  return kill((pid_t)pid, 0) == 0 || errno == EPERM;
#endif
}

auto LinkCable::open(string name, s32 want) -> bool {
  if(shared && sharedName != name) shared = nullptr;   //(the old one stays mapped: another thread may be in it)
  if(!shared) {
    sharedName = name;
#if defined(PLATFORM_WINDOWS)
    auto handle = CreateFileMappingA((HANDLE)-1, nullptr, 0x04 /* PAGE_READWRITE */, 0, sizeof(Shared), name);
    if(!handle) return false;
    shared = (Shared*)MapViewOfFile(handle, 0x0006 /* read, write */, 0, 0, sizeof(Shared));
    if(!shared) return false;
#else
    int fd = ::open(name, O_RDWR | O_CREAT, 0600);
    if(fd < 0) return false;
    auto p = ftruncate(fd, sizeof(Shared)) ? MAP_FAILED : mmap(nullptr, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    ::close(fd);
    if(p == MAP_FAILED) return false;
    shared = (Shared*)p;
#endif
  }
  for(u32 n : range(2)) {
    if(want >= 0 && (s32)n != want) continue;
    u32 pid = shared->side[n].pid;
    if(want < 0 && pid && linkAlive(pid)) continue;
    if(!shared->side[n].pid.compare_exchange_strong(pid, linkProcess())) continue;
    me = n;
    driven = 0x007f; shared->side[me].count = 0;
    clock = published = 0;
    shared->side[me].time = 0;
    detached = true; stillAt = ~0ull; interrupt = thLow = false; seen = 0;
    active = true;
    return true;
  }
  return false;   //two windows have it already
}

auto LinkCable::close() -> void {
  if(!active) return;
  active = false;
  shared->side[me].pid = 0;
}

auto LinkCable::plug(bool on) -> void {
  if(getenv("ARES_LINK") || inSession) return;
  if(!on) return close();
  if(active) return;
#if defined(PLATFORM_WINDOWS)
  open("Local\\ares-link-cable", -1);
#else
  open({"/tmp/ares-link-cable-", (u32)getuid()}, -1);
#endif
  static bool once = false;
  if(!once) { once = true; atexit([] { linkCable.close(); }); }
}

auto LinkCable::session(string name, u32 console) -> bool {
  if(!name) {
    if(inSession) close();
    inSession = false; patience = 200;
    return true;
  }
  close();
  if(!open(name, console - 1)) return false;
  inSession = true;
  patience = 15000;                     //(the two start and stop together: only a process that died is a pulled cable)
  detached = false;                     //in step from the first clock on
  shared->delta = 0;
  return true;
}

auto LinkCable::hash() -> u32 {
  u32 h = 0x811c9dc5;
  for(u32 n : range(cpu.ram.size())) h = (h ^ cpu.ram[n]) * 0x01000193;
  if(Mega32X()) for(u32 n : range(m32x.sdram.size())) h = (h ^ m32x.sdram[n]) * 0x01000193;
  return h;
}

auto LinkCable::environment() -> void {
  auto e = getenv("ARES_LINK");
  if(active || !e) return;
  auto colon = strrchr(e, ':');
  if(!colon || (colon[1] != '1' && colon[1] != '2')) { fprintf(stderr, "[link cable] ARES_LINK=<name>:<1|2>\n"); return; }
  string name = e; name.resize((u32)(colon - e));
  if(!open(name, colon[1] - '1')) { fprintf(stderr, "[link cable] %s: no\n", (const char*)name); return; }
  if(auto n = getenv("ARES_LINK_NOISE")) noise = atoi(n), noiseSeed = 12345 + me;
  patience = 30000;                     //(two scripts side by side: in step, however slow the computer)
  auto start = chrono::millisecond();
  while(!shared->side[!me].pid && chrono::millisecond() - start < 20000) usleep(1000);
  detached = !shared->side[!me].pid;
  shared->delta = 0;
  fprintf(stderr, "[link cable] console %u, %s\n", me + 1, detached ? "nobody at the other end" : "connected");
  atexit([] {
    fprintf(stderr, "[link cable] console %u: %llu port accesses, %llu waits, %llu line fights, %llu reads spoilt\n", linkCable.me + 1,
      (unsigned long long)linkCable.accesses, (unsigned long long)linkCable.waits, (unsigned long long)linkCable.fights,
      (unsigned long long)linkCable.flips);
    linkCable.close();
  });
}

auto LinkCable::wait() -> void {
  publish(); accesses++;
  auto& other = shared->side[!me];
  u64 time = other.time.load(std::memory_order_acquire);
  if(detached) {
    if(!other.pid || time == stillAt) return;
    if(stillAt == ~0ull) { stillAt = time; return; }   //(first look: does it move?)
    align(time); detached = false;
  }
  if(!other.pid && !inSession) { detached = true; stillAt = time; return; }
  auto behind = [&]() -> s64 {
    s64 delta = shared->delta.load(std::memory_order_acquire);
    return clock - (s64)time - (me ? -delta : delta);
  };
  if(behind() <= 0) return;
  if(behind() > FAR && patience < 1000) { align(time); return; }
  waits++;
  u32 n = 0; u64 last = time, since = 0;
  while(behind() > 0) {
    if(!other.pid && !inSession) { detached = true; stillAt = time; return; }
    if(++n >= 200) {
      std::this_thread::yield();
      if((n & 63) == 0) {
        auto now = chrono::millisecond();
        if(!since || time != last) { since = now; last = time; }
        else if(now - since > patience) { detached = true; stillAt = time; return; }
      }
    }
    time = other.time.load(std::memory_order_acquire);
  }
}

auto LinkCable::drive(n8 control, n8 latch) -> void {
  wait();
  if(interrupt != (bool)control.bit(7)) {
    //the I/O chip's HL output to the VDP is TH gated by TH-INT: switched on with TH low already, HL falls now. D32XR's link needs
    //it: it switches TH-INT off while it sends, and the other console may have pulled TH low meanwhile and waits for the answer
    interrupt = control.bit(7);
    if(!detached) follow();
    if(interrupt && !detached && thLow) vdp.irq.external.pending = 1;
  }
  u32 lines = (u32)(latch & 0x7f) | (u32)(control & 0x7f) << 8;
  if(lines == driven) return;
  driven = lines;
  auto& side = shared->side[me];
  u32 n = side.count.load(std::memory_order_relaxed);
  side.change[n % Changes].time = clock;
  side.change[n % Changes].lines = lines;
  side.count.store(n + 1, std::memory_order_release);
}

auto LinkCable::other(s64 time) -> u32 {
  auto& side = shared->side[!me];
  s64 delta = shared->delta.load(std::memory_order_acquire); if(me) delta = -delta;
  u32 count = side.count.load(std::memory_order_acquire);
  for(u32 n = count; n > 0 && count - n < Changes; n--) {   //(the other is at most one change past this console's time)
    auto& change = side.change[(n - 1) % Changes];
    if((s64)change.time.load() + delta < time) return change.lines;
  }
  return 0x007f;
}

auto LinkCable::edges() -> void {
  wait();
  if(detached) return;
  if(follow()) vdp.irq.external.pending = 1;
}

//the other's changes since the last look, each in turn: a pulse shorter than INTERRUPT counts too (D32XR's sender holds TH
//high for 117 clocks between two nibbles). True: TH fell
auto LinkCable::follow() -> bool {
  auto& side = shared->side[!me];
  s64 delta = shared->delta.load(std::memory_order_acquire); if(me) delta = -delta;
  u32 count = side.count.load(std::memory_order_acquire);
  if(count < seen) seen = 0, thLow = false;                //(it plugged in anew)
  if(count - seen > Changes / 2) seen = count - Changes / 2;
  bool fell = false;
  for(; seen < count; seen++) {
    auto& change = side.change[seen % Changes];
    if((s64)change.time.load() + delta >= clock) break;
    u32 lines = change.lines;
    bool low = lines & 0x2000 && !(lines & 0x20);
    if(low && !thLow) fell = true;
    thLow = low;
  }
  return fell;
}

auto LinkCable::lines() -> n8 {
  wait();
  if(detached) return 0x7f;
  u32 other = this->other(clock), mine = driven;
  u32 v = other & 0x7f, c = other >> 8 & 0x7f, m = mine >> 8 & 0x7f;
  if(c & m & 0x0f) fights++;
  u32 r = 0x7f;
  for(u32 b : {0, 1, 2, 3}) if(c & 1 << b && !(v & 1 << b)) r &= ~(1 << b);   //undriven lines are pulled up
  if(c & 0x20 && !(v & 0x20)) r &= ~0x40;                                      //its TR is our TH
  if(noise) {   //one of the six lines read wrong, the same reads in every run
    noiseSeed = noiseSeed * 1103515245 + 12345;
    if((noiseSeed >> 8) % noise == 0) { static const u8 line[6] = {1, 2, 4, 8, 0x20, 0x40}; r ^= line[(noiseSeed >> 4) % 6]; flips++; }
  }
  return r;
}
