struct Emulator {
  //emulators.cpp
  static auto construct() -> void;

  struct Firmware;
  virtual ~Emulator() = default;

  //emulator.cpp
  static auto enumeratePorts(string name) -> std::vector<InputPort>&;
  auto location() -> string;
  auto locate(const string& location, const string& suffix, const string& path = "", maybe<string> system = {}) -> string;
  auto region() -> string;
  auto load(const string& location) -> bool;
  auto load(std::shared_ptr<mia::Pak> pak, string& path) -> string;
  auto loadFirmware(const Firmware&) -> std::shared_ptr<vfs::file>;
  virtual auto unload() -> void;
  auto refresh() -> void;
  auto setBoolean(const string& name, bool value) -> bool;
  auto setOverscan(bool value) -> bool;
  auto setColorBleed(bool value) -> bool;
  auto error(const string& text) -> void;
  auto load(mia::Pak& node, string name) -> bool;
  auto save(mia::Pak& node, string name) -> bool;
  virtual auto input(ares::Node::Input::Input) -> void;
  auto inputKeyboard(string name) -> bool;
  auto handleLoadResult(LoadResult result) -> void;
  virtual auto load(Menu) -> void {}
  virtual auto load() -> LoadResult = 0;
  virtual auto loadTape(ares::Node::Object node, string location) -> bool { return false; }
  virtual auto unloadTape(ares::Node::Object node) -> void {}
  virtual auto save() -> bool { return true; }
  virtual auto pak(ares::Node::Object) -> std::shared_ptr<vfs::directory> = 0;
  virtual auto notify(const string& message) -> void {}
  virtual auto arcade() -> bool { return false; }
  virtual auto group() -> string { return manufacturer; }
  virtual auto portMenu(Menu& portMenu, ares::Node::Port port) -> void {}

  struct Firmware {
    string type;
    string region;
    string sha256;  //optional
    string location;
  };

  string manufacturer;
  string name;
  string medium;
  ares::Node::System root;
  std::vector<Firmware> firmware;
  std::shared_ptr<mia::Pak> system;
  std::shared_ptr<mia::Pak> game;
  std::shared_ptr<mia::Pak> gamepad;
  std::shared_ptr<mia::Pak> gb;
  std::vector<InputPort> ports;
  std::vector<string> inputBlacklist;
  std::vector<string> portBlacklist;

  struct Configuration {
    bool visible = true;  //whether or not to show this emulator in the load menu
    string game;          //the most recently used folder for games for each emulator core
  } configuration;

  struct Latch {
    u32 width = 0;
    u32 height = 0;
    u32 rotation = 0;
    bool changed = false;  //used to signal Program::main() to resize the presentation window
  } latch;

  //queue of pre-specified game locations; used by Program::load()
  std::vector<string> locationQueue;
};

extern std::vector<std::shared_ptr<Emulator>> emulators;
extern std::shared_ptr<Emulator> emulator;

//Mega CD 32X RAM carts (emulator/mega-cd-32x.cpp): the folder, and cart `slot`'s file (1-9)
auto ramCartDirectory() -> string;
auto ramCartName(u32 type) -> string;
auto ramCartLocation(u32 slot, u32 type) -> string;
#ifdef CORE_MD
namespace ares::MegaDrive {   //(md/md.hpp)
  auto option(string name, string value) -> bool;
  auto linkCableSide() -> u32;
  auto linkCableConnected() -> bool;
  auto linkCableSession(string name, u32 console) -> bool;
  auto linkCableUser() -> u8*;
  auto linkCableHash() -> u32;
}
#else
namespace ares::MegaDrive {   //(a build without the Mega Drive: no link cable)
  inline auto linkCableSession(string, u32) -> bool { return false; }
  inline auto linkCableUser() -> u8* { return nullptr; }
  inline auto linkCableHash() -> u32 { return 0; }
}
#endif
auto linkCableSide() -> u32;       //0 no link cable, 1 or 2: which console this window is
auto linkCableControls() -> bool;  //on the link cable with controls set for Controller Port 2: each window its own
