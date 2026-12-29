#include <cstdlib>
#include <cstdio>
#include <ctime>
#if !defined(_WIN32)
#include <fcntl.h>
#include <sched.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

LinkCable linkCable;

auto LinkCable::open() -> void {
#if !defined(_WIN32)
  auto e = getenv("ARES_LINK");
  if(side || !e) return;
  auto colon = strrchr(e, ':');
  if(!colon || (colon[1] != '1' && colon[1] != '2')) { fprintf(stderr, "[link cable] ARES_LINK=<file>:<1|2>\n"); return; }
  char path[1024]; snprintf(path, sizeof path, "%.*s", (int)(colon - e), e);
  int fd = ::open(path, O_RDWR | O_CREAT, 0600);
  if(fd < 0 || ftruncate(fd, sizeof(Side) * 2)) { fprintf(stderr, "[link cable] %s: no\n", path); return; }
  auto p = mmap(nullptr, sizeof(Side) * 2, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  ::close(fd);
  if(p == MAP_FAILED) return;
  me = colon[1] - '1';
  side = (Side*)p;
  side[me].time = 0; side[me].lines = 0x007f;
  __atomic_store_n(&side[me].state, 1u, __ATOMIC_RELEASE);
  time_t t0 = time(nullptr);
  while(__atomic_load_n(&side[!me].state, __ATOMIC_ACQUIRE) != 1) {
    usleep(1000);
    if(time(nullptr) - t0 > 20) { fprintf(stderr, "[link cable] nobody at the other end\n"); dead = true; break; }
  }
  fprintf(stderr, "[link cable] side %u on port 2\n", me + 1);
  static bool once = false; if(!once) { once = true; atexit([] { linkCable.close(); }); }
#endif
}

auto LinkCable::close() -> void {
  if(!side) return;
  __atomic_store_n(&side[me].state, 2u, __ATOMIC_RELEASE);
  fprintf(stderr, "[link cable] side %u: %llu port accesses, %llu waits, %llu line fights\n", me + 1,
    (unsigned long long)accesses, (unsigned long long)waits, (unsigned long long)fights);
  side = nullptr;
}

auto LinkCable::wait() -> void {
#if !defined(_WIN32)
  publish(); accesses++;
  if(dead) return;
  if(__atomic_load_n(&side[!me].time, __ATOMIC_ACQUIRE) + SLACK >= clock) return;
  waits++;
  u32 n = 0; time_t t0 = 0;
  while(__atomic_load_n(&side[!me].time, __ATOMIC_ACQUIRE) + SLACK < clock) {
    if(__atomic_load_n(&side[!me].state, __ATOMIC_ACQUIRE) != 1) { dead = true; return; }
    if(++n < 200) continue;
    sched_yield();
    if((n & 0xffff) == 0) {
      if(!t0) t0 = time(nullptr);
      if(time(nullptr) - t0 > 30) { fprintf(stderr, "[link cable] the other end stands still\n"); dead = true; return; }
    }
  }
#endif
}

auto LinkCable::drive(n8 control, n8 latch) -> void {
  wait();
  __atomic_store_n(&side[me].lines, (u32)(latch & 0x7f) | (u32)(control & 0x7f) << 8, __ATOMIC_RELEASE);
}

auto LinkCable::lines() -> n8 {
  wait();
  if(dead) return 0x7f;
  u32 other = __atomic_load_n(&side[!me].lines, __ATOMIC_ACQUIRE), mine = side[me].lines;
  u32 v = other & 0x7f, c = other >> 8 & 0x7f, m = mine >> 8 & 0x7f;
  if(c & m & 0x0f) fights++;
  u32 r = 0x7f;
  for(u32 b : {0, 1, 2, 3}) if(c & 1 << b && !(v & 1 << b)) r &= ~(1 << b);   //undriven lines are pulled up
  if(c & 0x20 && !(v & 0x20)) r &= ~0x40;                                      //its TR is our TH
  return r;
}
