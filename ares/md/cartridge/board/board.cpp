#include "urr-fx/urr_fx.h"
#include "dracx/dxm.h"   //DraculaX CD32X (docs/101): the EverDrive's 'dracx' engine, the PC Engine CD machine
#include "gotx/gotm.h"   //Gate of Thunder CD32X (docs/37): the EverDrive's 'gotx' engine, the same machine with its timer
#define SAPM_CXX_NS   //Sapphire CD32X (docs/66): the EverDrive's 'sapx' engine - the machine with the Arcade Card, in namespace sapx
namespace sapx {
#include "sapx/sapm.h"
}
extern "C" { long ares_sapx_frame = -1; }   //(Sapphire docs/68, local: the sapx engine's last frame - harness)
#include "cartfx/cartfx.h"
#include "dvfx/dvsfx/dvsfx.c"  //DevilutionCD32X FX's sound-effects core, its model (fpga/sfx/model, the definition)
#include "dvfx/dvlt/dvlt.c"    //DevilutionX_32X_SDFX's lights' core, its model (fpga/lt/model, the definition)
#include "dvfx/fxm/fxm.h"   //DevilutionCD32X FX: the renderer's model (the game's own, copied: dvfx/SOURCE.md5)   //the CD32X cart compositor (CD32X-BootCamp cartfx/): Hurrican, Jazz REV, SuperTux REV
#include "rrfx/rrfx_board.h"   //Road Rash CD32X (fpga/rrfx): the EverDrive's 'rrfx' renderer core
#include "ordbg/ordbg_model.h"   //OutRun CD32X (fpga/ordbg): the EverDrive's 'ordbg' debug core
#include "orfx/orfx_board.h"     //OutRun CD32X (fpga/orfx): the renderer core (with ordbg: 'orfx')
#include "shfx/shfx_board.h"     //Super Hang-On CD32X FX: the arcade's main CPU and video ('shfx')
#include "m92fx/m92fx_board.h"   //R-Type Leo MD-FX / Gun Force II CD-FX: the M92 core's window, a replay ('m92')
#include "tomba/tomba.h"     //Tomba CD32X's engine (MicroNut99/Tomba_CD32X fpga/): the PS1 drawing machine
namespace Board {

//U-R-R (MicroNut99/rev32xcd cartridge/fpga): the Mega EverDrive PRO FPGA core's engine, when the
//environment variable URR_FPGA is set: it answers 32X cartridge reads of 0x3F8000-0x3FFFFF.
static urrfx::Engine* urrFx = nullptr;

#include "standard.cpp"
#include "linear.cpp"
#include "banked.cpp"
#include "svp.cpp"
#include "j-cart.cpp"
#include "realtec.cpp"
#include "game-genie.cpp"
#include "ram-cart.cpp"
#include "arcade-card-engine.hpp"
#include "sapphire-cells.hpp"
#include "sapphire-huchost.hpp"
#include "mdp.hpp"
//(the merge of dvfx and doomsfx: both models are C files read into this one unit, unchanged - their file-level helpers
//share names, so DOOM's are renamed here around its include)
#define clamp16 doomsfx_clamp16
#define nargs doomsfx_nargs
#define run doomsfx_run
#define rd doomsfx_rd
#define ima_step doomsfx_ima_step
#define ima_idx doomsfx_ima_idx
#define music doomsfx_music
#include "doomsfx/doomsfx.c"  //DOOM CD32X's sound-effects core, its model (fpga/doomsfx/model, the definition)
#undef clamp16
#undef nargs
#undef run
#undef rd
#undef ima_step
#undef ima_idx
#undef music
#include "sdcard/sdcard.hpp"  //the SD card controllers (deep SD card storage): the PRO's MCU, the X7's SPI
#include "edio.hpp"          //the EverDrive's I/O registers and its MCU's file commands (Super Hang-On CD32X FX's saves)
#include "everdrive-pro.cpp"
#include "mega-32x.cpp"
#include "debugger.cpp"

auto Interface::main() -> void {
  step(cartridge->frequency());
}

auto Interface::step(u32 clocks) -> void {
  cartridge->step(clocks);
}

auto Interface::load(Memory::Readable<n16>& rom, string name) -> bool {
  rom.reset();
  if(auto fp = pak->read(name)) {
    rom.allocate(fp->size() >> 1);
    for(auto address : range(rom.size())) rom.program(address, fp->readm(2L));
    return true;
  }
  return false;
}

auto Interface::load(u32& addr, u32& size, Memory::Writable<n16>& wram, Memory::Writable<n8>& uram, Memory::Writable<n8>& lram, string name) -> bool {
  wram.reset();
  uram.reset();
  lram.reset();
  if(auto fp = pak->read(name)) {
    addr = fp->attribute("address").natural();
    size = fp->size() << 1;
    auto mode = fp->attribute("mode");
    if(mode == "word") {
      wram.allocate(fp->size() >> 1);
      for(auto address : range(wram.size())) wram.write(address, fp->readm(2L));
      return true;
    } else if(mode == "upper") {
      uram.allocate(fp->size());
      for(auto address : range(uram.size())) uram.write(address, fp->readm(1L));
      return true;
    } else if(mode == "lower") {
      lram.allocate(fp->size());
      for(auto address : range(lram.size())) lram.write(address, fp->readm(1L));
      return true;
    }
  }
  return false;
}

auto Interface::load(u32& addr, u32& size, M24C& m24c, string name) -> bool {
  m24c.reset();
  if(auto fp = pak->read(name)) {
    auto mode = fp->attribute("mode");
    addr = fp->attribute("address").natural();
    size = 1;
    m24c.reset();
    if(mode == "X24C01" ) m24c.load(M24C::Type::X24C01 );
    if(mode == "M24C01" ) m24c.load(M24C::Type::M24C01 );
    if(mode == "M24C02" ) m24c.load(M24C::Type::M24C02 );
    if(mode == "M24C04" ) m24c.load(M24C::Type::M24C04 );
    if(mode == "M24C08" ) m24c.load(M24C::Type::M24C08 );
    if(mode == "M24C16" ) m24c.load(M24C::Type::M24C16 );
    if(mode == "M24C32" ) m24c.load(M24C::Type::M24C32 );
    if(mode == "M24C64" ) m24c.load(M24C::Type::M24C64 );
    if(mode == "M24C65" ) m24c.load(M24C::Type::M24C65 );
    if(mode == "M24C128") m24c.load(M24C::Type::M24C128);
    if(mode == "M24C256") m24c.load(M24C::Type::M24C256);
    if(mode == "M24C512") m24c.load(M24C::Type::M24C512);
    if(m24c) {
      fp->read(m24c.memory, m24c.size());
      return true;
    }
  }
  return false;
}

auto Interface::save(Memory::Writable<n16>& wram, Memory::Writable<n8>& uram, Memory::Writable<n8>& lram, string name) -> bool {
  if(auto fp = pak->write(name)) {
    auto mode = fp->attribute("mode");
    if(mode == "word") {
      for(auto address : range(wram.size())) fp->writem(wram[address], 2L);
      return true;
    } else if(mode == "upper") {
      for(auto address : range(uram.size())) fp->writem(uram[address], 1L);
      return true;
    } else if(mode == "lower") {
      for(auto address : range(lram.size())) fp->writem(lram[address], 1L);
      return true;
    }
  }
  return false;
}

auto Interface::save(M24C& m24c, string name) -> bool {
  if(auto fp = pak->write(name)) {
    if(m24c) {
      fp->write(m24c.memory, m24c.size());
      return true;
    }
  }
  return false;
}

}
