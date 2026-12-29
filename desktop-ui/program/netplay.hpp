//Two consoles on the link cable, on two computers (Settings > Options > Link cable over the network).
//
//The cable itself does not go over the network: its handshakes would wait for the other computer dozens of times a packet.
//Instead each computer runs both consoles, from power-on, joined by the local cable (ares/md/controller/link-cable.hpp:
//the same buttons give the same two games, clock for clock), and only the buttons travel. The window is this player's
//console; the other player's runs in a second, unseen ares process ("the companion", --link-companion) that takes its
//buttons from the window's process through the cable's shared memory. A button counts `delay` frames after it was pressed,
//so that it is there on both computers in time; if it is not, both wait.
//
//UDP, one host and one who joins. Both must have the same game (its SHA-256 is compared) and the same ares; the host's
//settings that matter to the emulation hold on both. The cart starts blank and nothing is saved.
//Every 64 frames the two consoles' memories are summed on both computers and compared: a difference is reported.

struct Netplay {
  enum : u32 { Port = 32320, Version = 1, Ring = 256, HashEvery = 64 };
  enum class State : u32 { Off, Hosting, Joining, Running, Companion };

  //program thread (the user interface)
  auto host() -> void;
  auto join(string address) -> void;
  auto stop(string why = {}) -> void;      //the window's side ends it: the game goes on alone
  auto unloading() -> void;                //the game is being closed
  auto main() -> void;                     //once a turn of the interface: starts what the network thread has agreed
  auto statusText() -> string;
  auto companion(string session, u32 console) -> bool;   //this process is one
  auto companionStart() -> void;           //its game is loaded

  //emulation thread
  auto active() const -> bool { return state == State::Running || state == State::Companion; }
  auto frame() -> bool;                    //may the next frame run? (its buttons are here)
  auto idle() -> void;                     //until something may have changed
  auto ran() -> void;
  auto input(ares::Node::Input::Input) -> void;

  std::atomic<State> state{State::Off};
  bool starting = false;                   //(between the unload and the load that begin a session)

private:
  struct Memory {                          //the window and its companion (LinkCable::user)
    std::atomic<u32> have;                 //frames whose buttons are in `input`
    std::atomic<u32> quit;
    std::atomic<u32> ready[2];
    std::atomic<u32> frames[2];            //frames done, by console
    std::atomic<u32> window;               //the window's process
    u16 input[2][Ring];
    struct { std::atomic<u32> frame, hash; } sum[2][16];
  };
  auto memory() -> Memory* { return (Memory*)ares::MegaDrive::linkCableUser(); }

  auto publish() -> void;                  //buttons to the companion
  auto open(u32 port) -> bool;
  auto close() -> void;
  auto network() -> void;                  //the network thread
  auto receive(const u8* data, u32 size) -> void;
  auto sendHello() -> void;
  auto sendWelcome(u32 echo, u8 status) -> void;
  auto sendStart() -> void;
  auto sendData() -> void;
  auto sendBye() -> void;
  auto send(const std::vector<u8>&) -> void;
  auto describe() -> bool;                 //the loaded game: gameHash, gameName
  auto begin() -> void;
  auto end() -> void;
  auto restoreSettings() -> void;
  auto sample() -> u16;

  s64 socket = -1;
  std::thread thread;
  std::atomic<bool> threadQuit{false};
  std::condition_variable arrived;
  std::mutex mutex;                        //everything below

  alignas(8) u8 peer[128] = {}; u32 peerSize = 0;   //(a socket address)
  bool known = false;                      //`peer` is the other player
  u8  gameHash[32] = {};
  string gameName, systemName, location;
  u32 console = 0, session = 0, delay = 4, frameNumber = 0;
  bool agreed = false, sampled = false, left = false;
  string message;
  u64 lastHeard = 0, lastSent = 0, lastHello = 0, started = 0;
  u32 bestTrip = ~0u, trips = 0;
  u16 local[Ring] = {}, remote[Ring] = {};
  u32 localHave = 0, remoteHave = 0, remoteAck = 0;
  u16 latched = 0;
  struct Sum { u32 frame = 0, a = 0, b = 0; } mySum, theirSum;
  bool drifted = false;

  struct Settings { bool tmss, ramCart, timing, interpreter, linkCable, runAhead, rewind; u32 type; string prefer, saves; } mine, theirs;
  bool swapped = false;
};
extern Netplay netplay;
