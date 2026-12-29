#include "../desktop-ui.hpp"

#if defined(PLATFORM_WINDOWS)
  #include <nall/windows/windows.hpp>
  #include <winsock2.h>
  #include <ws2tcpip.h>
#else
  #include <ifaddrs.h>
  #include <arpa/inet.h>
  #include <sys/select.h>
  #include <signal.h>
#endif

Netplay netplay;

static auto netProcess() -> u32 {
  #if defined(PLATFORM_WINDOWS)
  return (u32)GetCurrentProcessId();
  #else
  return (u32)getpid();
  #endif
}
static auto netAlive(u32 pid) -> bool {
  #if defined(PLATFORM_WINDOWS)
  auto handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, false, pid);
  if(!handle) return false;
  DWORD code = 0;
  bool alive = GetExitCodeProcess(handle, &code) && code == STILL_ACTIVE;
  CloseHandle(handle);
  return alive;
  #else
  return kill((pid_t)pid, 0) == 0 || errno == EPERM;
  #endif
}
static auto netProgram() -> string {
  #if defined(PLATFORM_WINDOWS)
  wchar_t path[1024] = {};
  GetModuleFileNameW(nullptr, path, 1023);
  return (const char*)utf8_t(path);
  #elif defined(PLATFORM_LINUX)
  char path[PATH_MAX + 1] = {};
  if(readlink("/proc/self/exe", path, PATH_MAX) > 0) return path;
  #endif
  return program.location;
}
//sleeps of a millisecond, not of Windows' usual sixteen
static auto netTimer() -> void {
  #if defined(PLATFORM_WINDOWS)
  static bool done = false;
  if(done) return;
  done = true;
  if(auto library = LoadLibraryW(L"winmm.dll")) {
    if(auto begin = (UINT (WINAPI*)(UINT))(void*)GetProcAddress(library, "timeBeginPeriod")) begin(1);
  }
  #endif
}

static const u8 NetMagic[4] = {'A', 'R', 'L', 'N'};
enum : u8 { NetHello = 1, NetWelcome, NetStart, NetData, NetBye };
enum : u8 { NetOK, NetOtherGame, NetOtherVersion, NetBusy };
static const char* const NetButtons[12] = {"Up", "Down", "Left", "Right", "A", "B", "C", "X", "Y", "Z", "Mode", "Start"};

struct NetWriter {
  std::vector<u8> data;
  NetWriter(u8 type) { for(u8 b : NetMagic) data.push_back(b); data.push_back(type); u8v(Netplay::Version); }
  auto u8v(u8 v) -> NetWriter& { data.push_back(v); return *this; }
  auto u16v(u16 v) -> NetWriter& { return u8v(v), u8v(v >> 8); }
  auto u32v(u32 v) -> NetWriter& { return u16v(v), u16v(v >> 16); }
  auto text(const string& s) -> NetWriter& { u32 n = min(200u, (u32)s.size()); u8v(n); for(u32 i : range(n)) u8v(s[i]); return *this; }
};
struct NetReader {
  const u8* p; const u8* e; bool ok = true;
  auto u8v() -> u8 { if(p >= e) { ok = false; return 0; } return *p++; }
  auto u16v() -> u16 { u16 a = u8v(); return a | u8v() << 8; }
  auto u32v() -> u32 { u32 a = u16v(); return a | (u32)u16v() << 16; }
  auto text() -> string { string s; u32 n = u8v(); for(u32 i = 0; i < n && ok; i++) s.append((char)u8v()); return s; }
};

// ------------------------------------------------------------------------------------------------ the user interface

auto Netplay::describe() -> bool {
  if(!emulator || !emulator->game || !emulator->game->pak) return message = "Load the game first", false;
  if(emulator->name != "Mega 32X" && emulator->name != "Mega Drive") return message = "Only for Mega Drive and 32X cartridges", false;
  if(emulator->game->pak->attribute("megacd").boolean()) return message = "Not for games that need the Sega CD", false;
  auto rom = emulator->game->pak->read("program.rom");
  if(!rom) return message = "This game can't be played over the network", false;
  location = emulator->game->location;
  systemName = emulator->name;
  gameName = Location::prefix(location);
  Hash::SHA256 hash;
  hash.input(std::span<const u8>{rom->data(), (size_t)rom->size()});
  //the cart's FPGA core and MD+ are part of the game
  auto rbf = file::read({Location::path(location), "mega-pro.rbf"});
  hash.input(std::span<const u8>{rbf.data(), rbf.size()});
  hash.input((u8)file::exists({Location::path(location), gameName, ".cue"}));
  auto digest = hash.output();
  for(u32 n : range(32)) gameHash[n] = digest[n];
  return true;
}

auto Netplay::host() -> void {
  Program::Guard guard;
  if(state != State::Off) return;
  if(!describe()) return;
  if(!open(Port)) { message = {"Can't use port ", (u32)Port, " (is another ares hosting?)"}; return; }
  console = 1; known = false; agreed = false; message = {};
  session = (u32)(chrono::nanosecond() >> 4) ^ 0x5a17c0de;
  auto& s = settings;
  theirs = {s.megadrive.tmss, s.megadrive.ramCart, s.megadrive.realHardwareTiming, s.general.forceInterpreter, false, false, false,
            s.megadrive.ramCartType, s.boot.prefer, {}};
  state = State::Hosting;
}

auto Netplay::join(string address) -> void {
  Program::Guard guard;
  if(state != State::Off) return;
  if(!describe()) return;
  address.strip();
  if(!address) { message = "Type the host's address first"; return; }
  string port = string{(u32)Port};
  if(auto colon = address.find(":")) { port = slice(address, *colon + 1); address = slice(address, 0, *colon); }
  if(!open(0)) { message = "The network can't be used"; return; }
  addrinfo hints = {}; hints.ai_family = AF_INET; hints.ai_socktype = SOCK_DGRAM;
  addrinfo* found = nullptr;
  if(getaddrinfo(address, port, &hints, &found) || !found) { close(); message = {"No such address: ", address}; return; }
  memory::copy(peer, found->ai_addr, found->ai_addrlen); peerSize = found->ai_addrlen;
  freeaddrinfo(found);
  console = 2; known = true; agreed = false; message = {};
  bestTrip = ~0u; trips = 0; lastHeard = 0; started = chrono::millisecond();
  state = State::Joining;
}

auto Netplay::main() -> void {
  if(state == State::Companion) {
    auto m = memory();
    static u64 looked = 0; u64 now = chrono::millisecond();
    bool gone = false;
    if(m && now - looked > 1000) { looked = now; gone = m->window && !netAlive(m->window); }
    if(!m || m->quit || gone) program.quit();
    return;
  }
  bool go = false; string why; bool stopping = false;
  {
    std::lock_guard<std::mutex> lock(mutex);
    if((state == State::Hosting || state == State::Joining) && agreed) go = true;
    if(state == State::Running) {
      if(left) stopping = true, why = "The other player has left";
      else if(chrono::millisecond() - lastHeard > 10'000) stopping = true, why = "The connection is lost";
    }
    if(state == State::Joining && left) stopping = true, why = message;
  }
  if(go) return begin();
  if(stopping) stop(why);
}

//both have agreed: the game again from power-on, on both computers, with its companion
auto Netplay::begin() -> void {
  Program::Guard guard;
  auto system = emulator;
  string game = location;
  starting = true;
  program.unload();

  auto& s = settings;
  mine = {s.megadrive.tmss, s.megadrive.ramCart, s.megadrive.realHardwareTiming, s.general.forceInterpreter, s.megadrive.linkCable,
          s.general.runAhead, s.general.rewind, s.megadrive.ramCartType, s.boot.prefer, s.paths.saves};
  swapped = true;
  s.megadrive.tmss = theirs.tmss; s.megadrive.ramCart = theirs.ramCart; s.megadrive.realHardwareTiming = theirs.timing;
  s.general.forceInterpreter = theirs.interpreter; s.megadrive.ramCartType = theirs.type; s.boot.prefer = theirs.prefer;
  s.megadrive.linkCable = false; s.general.runAhead = false; s.general.rewind = false;
  string scratch{Path::temporary(), "ares-link-", (u32)(chrono::nanosecond() / 1000)};
  directory::create({scratch, "-a/"}); directory::create({scratch, "-b/"});
  s.paths.saves = {scratch, "-a/"};      //(no earlier save on one computer only)

  #if defined(PLATFORM_WINDOWS)
  string name{"Local\\ares-net-", netProcess(), "-", session};
  #else
  string name{"/tmp/ares-net-", netProcess(), "-", session};
  #endif
  std::unique_lock<std::mutex> lock(mutex);
  frameNumber = 0; localHave = remoteHave = delay; remoteAck = 0;    //(the first `delay` frames: no button)
  memory::fill<u16>(local, Ring); memory::fill<u16>(remote, Ring);
  mySum = theirSum = {}; drifted = left = sampled = false; latched = 0;
  lastHeard = chrono::millisecond();
  lock.unlock();
  netTimer();

  bool good = ares::MegaDrive::linkCableSession(name, console);
  if(good) {
    auto m = memory();
    m->window = netProcess();
    auto flag = [](bool v) -> string { return v ? "true" : "false"; };
    invoke(netProgram(), "--kiosk", "--system", system->name, "--link-companion", string{name, ",", 3 - console},
      "--setting", string{"MegaDrive/TMSS=", flag(s.megadrive.tmss)},
      "--setting", string{"MegaDrive/RAMCart=", flag(s.megadrive.ramCart)},
      "--setting", string{"MegaDrive/RAMCartType=", s.megadrive.ramCartType},
      "--setting", string{"MegaDrive/RealHardwareTiming=", flag(s.megadrive.realHardwareTiming)},
      "--setting", string{"General/ForceInterpreter=", flag(s.general.forceInterpreter)},
      "--setting", string{"Boot/Prefer=", s.boot.prefer},
      "--setting", string{"MegaDrive/SDCard=", s.megadrive.sdCard},          //(this computer's own card folder)
      "--setting", string{"MegaDrive/RAMCartLauncher=", s.megadrive.ramCartLauncher},
      "--setting", string{"Paths/Saves=", scratch, "-b/"},
      game);
    state = State::Running;
    good = program.load(system, game);
    if(good) memory()->ready[console - 1] = 1;
  }
  starting = false;
  if(!good) { stop("The game did not start"); return; }
  program.showMessage({"Link cable: playing as console ", console});
}

auto Netplay::restoreSettings() -> void {
  if(!swapped) return;
  swapped = false;
  auto& s = settings;
  s.megadrive.tmss = mine.tmss; s.megadrive.ramCart = mine.ramCart; s.megadrive.realHardwareTiming = mine.timing;
  s.general.forceInterpreter = mine.interpreter; s.megadrive.ramCartType = mine.type; s.boot.prefer = mine.prefer;
  s.megadrive.linkCable = mine.linkCable; s.general.runAhead = mine.runAhead; s.general.rewind = mine.rewind; s.paths.saves = mine.saves;
}

auto Netplay::stop(string why) -> void {
  Program::Guard guard;
  if(state == State::Off || state == State::Companion) return;
  bool running = state == State::Running;
  { std::lock_guard<std::mutex> lock(mutex); if(known) { sendBye(); sendBye(); } }
  end();
  message = why;
  if(running && why) program.showMessage({"Link cable: ", why, ". The game goes on alone"});
}

auto Netplay::unloading() -> void {
  if(starting || state != State::Running) return;
  stop();
}

auto Netplay::end() -> void {
  state = State::Off;
  if(auto m = memory()) m->quit = 1;
  ares::MegaDrive::linkCableSession({}, 0);
  close();
  restoreSettings();
}

auto Netplay::statusText() -> string {
  std::lock_guard<std::mutex> lock(mutex);
  u64 now = chrono::millisecond();
  switch(state) {
  case State::Hosting: {
    string list;
    #if defined(PLATFORM_WINDOWS)
    char name[256] = {};
    if(!gethostname(name, sizeof(name) - 1)) {
      addrinfo hints = {}; hints.ai_family = AF_INET; hints.ai_socktype = SOCK_DGRAM;
      addrinfo* found = nullptr;
      if(!getaddrinfo(name, nullptr, &hints, &found)) for(auto a = found; a; a = a->ai_next) {
        char text[64] = {};
        inet_ntop(AF_INET, &((sockaddr_in*)a->ai_addr)->sin_addr, text, sizeof(text));
        if(!list.find(text)) list.append(list ? " or " : "", text);
      }
      if(found) freeaddrinfo(found);
    }
    #else
    ifaddrs* found = nullptr;
    if(!getifaddrs(&found)) for(auto a = found; a; a = a->ifa_next) {
      if(!a->ifa_addr || a->ifa_addr->sa_family != AF_INET) continue;
      char text[64] = {};
      inet_ntop(AF_INET, &((sockaddr_in*)a->ifa_addr)->sin_addr, text, sizeof(text));
      if(string{text} != "127.0.0.1") list.append(list ? " or " : "", text);
    }
    if(found) freeifaddrs(found);
    #endif
    return {"Hosting \"", gameName, "\". This computer: ", list ? list : string{"no address"}, ". Waiting for the other player ..."};
  }
  case State::Joining: return now - started < 10'000 ? "Looking for the host ..." : "No answer yet. Check the address, and that the host's firewall or router lets ares (UDP port 32320) through";
  case State::Running:
    if(drifted) return "The two computers' games have drifted apart: end it and start again";
    if(now - lastHeard > 1500) return {"Console ", console, ": waiting for the other computer (", (now - lastHeard) / 1000, " s)"};
    return {"Link cable over the network: console ", console, ", delay ", delay, " frames"};
  default: return message;
  }
}

// --------------------------------------------------------------------------------------------------- the companion

auto Netplay::companion(string sessionName, u32 n) -> bool {
  if(n < 1 || n > 2 || !ares::MegaDrive::linkCableSession(sessionName, n)) return false;
  console = n;
  netTimer();
  state = State::Companion;
  return true;
}

auto Netplay::companionStart() -> void {
  if(state == State::Companion) memory()->ready[console - 1] = 1;
}

// --------------------------------------------------------------------------------------------- the emulation thread

auto Netplay::frame() -> bool {
  auto m = memory();
  if(!m) return true;
  if(state == State::Companion) {
    if(m->quit || !m->ready[0] || !m->ready[1] || m->have <= frameNumber) return false;
    latched = m->input[console - 1][frameNumber % Ring];
    return true;
  }
  if(!m->ready[2 - console]) return false;                        //(the companion is still loading)
  if(m->frames[2 - console] + 4 < frameNumber) return false;      //(it is behind: a game that does not use the cable)
  std::lock_guard<std::mutex> lock(mutex);
  if(!sampled) {
    if(localHave - remoteAck >= Ring - 32) return false;
    local[localHave % Ring] = sample();
    static const bool log = getenv("ARES_NET_LOG") != nullptr; static u16 before = 0;
    if(log && local[localHave % Ring] != before) { before = local[localHave % Ring]; print("[pad] frame ", localHave, " ", hex(before, 3L), "\n"); }
    localHave++;
    sampled = true;
    sendData();
  }
  if(remoteHave <= frameNumber) return false;                     //(the other player's buttons are not here yet)
  sampled = false;
  latched = local[frameNumber % Ring];
  publish();
  return true;
}

//the buttons to the companion as soon as they are known, also from the network thread: the two consoles' frames do not end
//at the same moment, so the companion may need the next frame's while this console waits at the cable for the companion
auto Netplay::publish() -> void {   //(mutex held)
  auto m = memory();
  if(!m) return;
  u32 to = min(localHave, remoteHave);
  for(u32 n = m->have; n < to; n++) {
    m->input[console - 1][n % Ring] = local[n % Ring];
    m->input[2 - console][n % Ring] = remote[n % Ring];
    m->have = n + 1;
  }
}

auto Netplay::idle() -> void {
  if(state == State::Companion) { usleep(250); return; }
  std::unique_lock<std::mutex> lock(mutex);
  arrived.wait_for(lock, std::chrono::milliseconds(1));
}

auto Netplay::ran() -> void {
  auto m = memory();
  if(!m) return;
  frameNumber++;
  m->frames[console - 1] = frameNumber;
  if(frameNumber % HashEvery == 0) {
    auto& sum = m->sum[console - 1][frameNumber / HashEvery % 16];
    sum.hash = ares::MegaDrive::linkCableHash();
    sum.frame = frameNumber;
  }
  if(state != State::Running || frameNumber % HashEvery != 32) return;
  //both consoles' sums of a while ago
  u32 at = (frameNumber / HashEvery) * HashEvery;
  if(!at) return;
  auto& a = m->sum[0][at / HashEvery % 16]; auto& b = m->sum[1][at / HashEvery % 16];
  std::lock_guard<std::mutex> lock(mutex);
  if(a.frame == at && b.frame == at) mySum = {at, a.hash, b.hash};
  static const bool log = getenv("ARES_NET_LOG") != nullptr;
  if(log && mySum.frame == at) print("[net] frame ", at, " sums ", hex(mySum.a, 8L), " ", hex(mySum.b, 8L), "\n");
}

//what the player holds now: the controls of Controller Port 1
auto Netplay::sample() -> u16 {
  //ARES_NET_PRESS=<frame>:<buttons, hex>,... (the tests: held from that frame on)
  static const string pressed = getenv("ARES_NET_PRESS") ? getenv("ARES_NET_PRESS") : "";
  if(pressed) {
    static const auto script = nall::split(pressed, ",");
    u16 held = 0;
    for(auto& entry : script) {
      auto part = nall::split(entry, ":");
      if(part.size() == 2 && part[0].natural() <= localHave) held = part[1].hex();
    }
    return held;
  }
  if(settings.input.defocus != "Allow" && !ruby::video.fullScreen() && !presentation.focused()) return 0;
  lock_guard<recursive_mutex> inputLock(program.inputMutex);
  u16 held = 0;
  for(auto& port : emulator->ports) {
    if(port.name != "Controller Port 1") continue;
    for(auto& device : port.devices) {
      if(device.name != "Fighting Pad") continue;
      for(auto& node : device.inputs) {
        for(u32 n : range(12)) if(node.name == NetButtons[n] && node.effectiveMapping().pressed()) held |= 1 << n;
      }
    }
  }
  return held;
}

auto Netplay::input(ares::Node::Input::Input input) -> void {
  auto button = input->cast<ares::Node::Input::Button>();
  if(!button) return;
  auto device = ares::Node::parent(input);
  auto port = device ? ares::Node::parent(device) : ares::Node::Object{};
  bool held = false;
  if(port && port->name() == "Controller Port 1") {
    for(u32 n : range(12)) if(input->name() == NetButtons[n]) held = latched >> n & 1;
  }
  button->setValue(held);
}

// ----------------------------------------------------------------------------------------------- the network thread

auto Netplay::open(u32 port) -> bool {
  close();
  #if defined(PLATFORM_WINDOWS)
  static bool started = false;
  if(!started) { WSADATA data; if(WSAStartup(MAKEWORD(2, 2), &data)) return false; started = true; }
  #endif
  socket = (s64)::socket(AF_INET, SOCK_DGRAM, 0);
  if(socket < 0) return false;
  sockaddr_in address = {};
  address.sin_family = AF_INET; address.sin_port = htons(port); address.sin_addr.s_addr = htonl(INADDR_ANY);
  if(::bind(socket, (sockaddr*)&address, sizeof(address))) { close(); return false; }
  #if defined(PLATFORM_WINDOWS)
  //(a "port unreachable" from the other end must not make recvfrom fail)
  DWORD off = 0, bytes = 0; WSAIoctl(socket, 0x9800000c /* SIO_UDP_CONNRESET */, &off, sizeof(off), nullptr, 0, &bytes, nullptr, nullptr);
  #endif
  known = agreed = left = false; lastHello = lastSent = 0;
  threadQuit = false;
  thread = std::thread([this] { network(); });
  return true;
}

auto Netplay::close() -> void {
  threadQuit = true;
  if(thread.joinable()) thread.join();
  if(socket >= 0) {
    #if defined(PLATFORM_WINDOWS)
    closesocket(socket);
    #else
    ::close(socket);
    #endif
  }
  socket = -1;
}

auto Netplay::network() -> void {
  //ARES_NET_TEST=<delay ms>,<jitter ms>,<loss %>: a bad line, for the tests
  u32 testDelay = 0, testJitter = 0, testLoss = 0;
  if(auto e = getenv("ARES_NET_TEST")) sscanf(e, "%u,%u,%u", &testDelay, &testJitter, &testLoss);
  struct Late { u64 at; std::vector<u8> data; };
  std::vector<Late> late; u32 seed = 1;

  while(!threadQuit) {
    fd_set set; FD_ZERO(&set); FD_SET(socket, &set);
    timeval time = {0, 2000};
    if(::select((int)socket + 1, &set, nullptr, nullptr, &time) > 0) {
      u8 buffer[2048];
      sockaddr_storage from = {}; socklen_t size = sizeof(from);
      auto length = ::recvfrom(socket, (char*)buffer, sizeof(buffer), 0, (sockaddr*)&from, &size);
      if(length >= 6 && !memcmp(buffer, NetMagic, 4)) {
        std::lock_guard<std::mutex> lock(mutex);
        auto a = (sockaddr_in*)&from; auto b = (sockaddr_in*)peer;
        bool same = known && a->sin_addr.s_addr == b->sin_addr.s_addr && a->sin_port == b->sin_port;
        if(state == State::Hosting && !same && !agreed && buffer[4] == NetHello) { memory::copy(peer, &from, size); peerSize = size; known = same = true; }
        if(same) {
          if(testDelay | testJitter | testLoss) {
            seed = seed * 1103515245 + 12345;
            if((seed >> 8) % 100 >= testLoss) late.push_back({chrono::millisecond() + testDelay + (testJitter ? (seed >> 16) % testJitter : 0), {buffer, buffer + length}});
          } else receive(buffer, length);
        }
      }
    }
    std::lock_guard<std::mutex> lock(mutex);
    u64 now = chrono::millisecond();
    for(u32 n = 0; n < late.size();) {
      if(late[n].at > now) { n++; continue; }
      auto data = std::move(late[n].data); late.erase(late.begin() + n);
      receive(data.data(), data.size());
    }
    if(state == State::Joining && !agreed && !left && now - lastHello >= 100) { lastHello = now; trips >= 5 ? sendStart() : sendHello(); }
    if(state == State::Running || agreed) {
      //again what the other has not said it has; and a sign of life
      u32 every = localHave > remoteAck ? 12 : 100;
      if(now - lastSent >= every) sendData();
    }
  }
}

auto Netplay::receive(const u8* data, u32 size) -> void {
  NetReader in{data + 5, data + size};
  u8 type = data[4], version = in.u8v();
  u64 now = chrono::millisecond();

  if(type == NetHello && console == 1) {
    u32 echo = in.u32v();
    bool same = true;
    for(u32 n : range(32)) if(in.u8v() != gameHash[n]) same = false;
    if(!in.ok) return;
    sendWelcome(echo, state != State::Hosting || agreed ? NetBusy : version != Version ? NetOtherVersion : !same ? NetOtherGame : NetOK);
    if(version != Version || !same) known = false;                //(the next one may be the right one)
    return;
  }
  if(version != Version && type != NetWelcome) return;

  if(type == NetWelcome && state == State::Joining && !agreed) {
    u32 echo = in.u32v(); u8 status = in.u8v();
    session = in.u32v();
    u8 flags = in.u8v(); u32 cart = in.u8v(); string prefer = in.text(), name = in.text();
    if(!in.ok) return;
    if(status == NetBusy) { left = true; message = "The host is already playing"; return; }
    if(status == NetOtherVersion) { left = true; message = "The other computer has a different ares: use the same one on both"; return; }
    if(status == NetOtherGame) { left = true; message = {"Not the same game: the host has \"", name, "\" (or another version of it)"}; return; }
    theirs = {(flags & 1) != 0, (flags & 2) != 0, (flags & 4) != 0, (flags & 8) != 0, false, false, false, cart, prefer, {}};
    bestTrip = min(bestTrip, (u32)now - echo);
    trips++;
    //half the round trip, in frames, and two for the line's and the computers' unevenness
    delay = max(2u, min(20u, (bestTrip * 60 / 1000 + 1) / 2 + 2));
    return;
  }
  if(type == NetStart && state == State::Hosting && !agreed) {
    if(in.u32v() != session) return;
    u32 d = in.u8v();
    if(!in.ok || d < 2 || d > 20) return;
    delay = d; localHave = remoteHave = delay; remoteAck = 0; lastHeard = now;
    agreed = true;
    sendData();                                                   //(the answer: the first `delay` frames)
    return;
  }
  if(in.u32v() != session) return;
  if(type == NetBye) { left = true; if(state == State::Joining) message = "The host has stopped"; return; }
  if(type != NetData) return;
  lastHeard = now;
  if(state == State::Joining && !agreed) { agreed = true; localHave = remoteHave = delay; remoteAck = 0; }
  if(state != State::Running) return;
  u32 ack = in.u32v(), first = in.u32v(), count = in.u8v();
  u16 values[256];
  for(u32 n : range(count)) values[n] = in.u16v();
  Sum sum; sum.frame = in.u32v(); sum.a = in.u32v(); sum.b = in.u32v();
  if(!in.ok) return;
  if(ack > remoteAck && ack <= localHave) remoteAck = ack;
  for(u32 n : range(count)) {
    if(first + n != remoteHave) continue;
    if(remoteHave - frameNumber >= Ring - 32) break;
    remote[remoteHave % Ring] = values[n];
    remoteHave++;
  }
  publish();
  if(remoteHave > frameNumber) arrived.notify_one();
  if(sum.frame) theirSum = sum;
  if(theirSum.frame && theirSum.frame == mySum.frame && (theirSum.a != mySum.a || theirSum.b != mySum.b) && !drifted) {
    drifted = true;
    print("[net] frame ", mySum.frame, ": the consoles differ from the other computer's (", hex(mySum.a, 8L), " ", hex(theirSum.a, 8L), ", ",
          hex(mySum.b, 8L), " ", hex(theirSum.b, 8L), ")\n");
  }
}

auto Netplay::send(const std::vector<u8>& data) -> void {
  ::sendto(socket, (const char*)data.data(), data.size(), 0, (sockaddr*)peer, peerSize);
}
auto Netplay::sendHello() -> void {
  NetWriter out{NetHello};
  out.u32v((u32)chrono::millisecond());
  for(u8 b : gameHash) out.u8v(b);
  send(out.data);
}
auto Netplay::sendWelcome(u32 echo, u8 status) -> void {
  NetWriter out{NetWelcome};
  out.u32v(echo).u8v(status).u32v(session);
  out.u8v(theirs.tmss | theirs.ramCart << 1 | theirs.timing << 2 | theirs.interpreter << 3).u8v(theirs.type);
  out.text(theirs.prefer).text(gameName);
  send(out.data);
}
auto Netplay::sendStart() -> void { send(NetWriter{NetStart}.u32v(session).u8v(delay).data); }
auto Netplay::sendBye() -> void { send(NetWriter{NetBye}.u32v(session).data); }
auto Netplay::sendData() -> void {
  NetWriter out{NetData};
  u32 first = max(remoteAck, delay), count = localHave > first ? min(120u, localHave - first) : 0;
  out.u32v(session).u32v(remoteHave).u32v(first).u8v(count);
  for(u32 n : range(count)) out.u16v(local[(first + n) % Ring]);
  out.u32v(mySum.frame).u32v(mySum.a).u32v(mySum.b);
  send(out.data);
  lastSent = chrono::millisecond();
}
