namespace Board {

struct Interface {
  VFS::Pak pak;

  Interface(Cartridge& cartridge) : cartridge(cartridge) {}
  virtual ~Interface() = default;
  virtual auto frequency() -> u32 { return 1; }
  virtual auto load() -> void {}
  virtual auto unload() -> void {}
  virtual auto save() -> void {}
  virtual auto main() -> void;
  virtual auto step(u32 clocks) -> void;
  virtual auto read(n1 upper, n1 lower, n24 address, n16 data) -> n16 { return data; }
  virtual auto write(n1 upper, n1 lower, n24 address, n16 data) -> void {}
  virtual auto readIO(n1 upper, n1 lower, n24 address, n16 data) -> n16 { return data; }
  virtual auto writeIO(n1 upper, n1 lower, n24 address, n16 data) -> void {}
  //a 68000 write that did not go to the cartridge (RAM, the VDP, the Mega CD, the 32X): a board whose
  //memory the console can disturb with such a write (the Mega EverDrive PRO with W = 1) models it here
  virtual auto disturb(n24 address, n16 data) -> void {}
  //a 68000 write to the cart's first 512 KB with the 32X on: the cart's memory there takes none (mega-32x.cpp), but
  //the bus carries it - the Mega EverDrive PRO's MD+ registers (mdp.hpp) see it
  virtual auto writeBus(n1 upper, n1 lower, n24 address, n16 data) -> void {}
  //an SH2 read of the cart while the 68000 holds RV = 1: a real cartridge is held off by the 32X until
  //RV = 0; a board that answers the SH2 anyway, with garbage, returns true (the Mega EverDrive PRO)
  virtual auto answersDuringRV() -> bool { return false; }
  //an SH2 read of the cart (address: the cart's byte address, 0-0x3FFFFF; fill: part of a cache line fill) with the
  //32X's console timing on ("board" in ARES_32X_TIMING): the clocks x 16 this board adds to the 32X's cart read cost
  //(the Mega EverDrive PRO's cartfx window: CFXTEST 4 on the console, README-CD32X.md)
  virtual auto sh2ReadExtra16(n24 address, bool fill) -> u32 { return 0; }
  virtual auto vblank(bool line) -> void {}
  virtual auto hblank(bool line) -> void {}
  virtual auto power(bool reset) -> void {}
  virtual auto serialize(serializer&) -> void {}

  auto load(Memory::Readable<n16>& rom, string name) -> bool;
  auto load(u32& addr, u32 &size, Memory::Writable<n16>& wram, Memory::Writable<n8>& uram, Memory::Writable<n8>& lram, string name) -> bool;
  auto load(u32& addr, u32 &size, M24C& m24c, string name) -> bool;

  auto save(Memory::Writable<n16>& wram, Memory::Writable<n8>& uram, Memory::Writable<n8>& lram, string name) -> bool;
  auto save(M24C& m24c, string name) -> bool;

  maybe<Cartridge&> cartridge;
};

}
