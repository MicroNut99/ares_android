struct MegaCD32X : Emulator {
  MegaCD32X();
  auto load() -> LoadResult override;
  auto load(Menu) -> void override;
  auto unload() -> void override;
  auto save() -> bool override;
  auto pak(ares::Node::Object) -> std::shared_ptr<vfs::directory> override;

  auto saveRamCart() -> void;
  auto makeRamCart(u32 slot) -> void;

  u32 regionID = 0;
  sTimer discTrayTimer;
  std::shared_ptr<vfs::directory> ramCart;  //MicroNut99 RAM cart / 16MB-PCB-CD32X in the cartridge slot
  string ramCartFile;
};

//16 MB carts 1-9, one file each, like separate physical carts: a cart is shared by every
//CD32X disc that runs with it. Kept in ares' Systems folder (next to ares.exe on Windows,
//or Settings > Paths > Home).
auto ramCartDirectory() -> string {
  #if defined(PLATFORM_WINDOWS)
  string directory = settings.paths.home ? settings.paths.home : string{Path::program(), "Systems/"};
  #else
  string directory = mia::homeLocation();
  #endif
  directory::create(directory);
  return directory;
}

//type 0: the 16MB-PCB-CD32X (paged); 1: a Mega EverDrive PRO (extended SSF mapper), as EDBOOT leaves it; 2: a Mega
//EverDrive X7 (the same mapper, no MCU, its SD card by SPI - ares/md/cartridge/board/everdrive-pro.cpp)
auto ramCartName(u32 type) -> string {
  return type == 2 ? "EverDrive X7 16 MB" : type == 1 ? "EverDrive PRO 16 MB" : "RAM Cart 16 MB";
}

auto ramCartLocation(u32 slot, u32 type) -> string {
  string directory = ramCartDirectory();
  string location{directory, ramCartName(type), "-", slot, ".ram"};
  //the first build kept one cart as "RAM Cart 16 MB.ram": that becomes cart 1
  string previous{directory, "RAM Cart 16 MB.ram"};
  if(type == 0 && slot == 1 && !file::exists(location) && file::exists(previous)) file::move(previous, location);
  return location;
}

//the 16 MB cart `slot` (1-9), from its file; a new cart is blank (0xff). `launcher`: the ROM a
//Mega EverDrive PRO boots first (type 1 only); none: the disc boots. Also used by Mega 32X:
//a ROM loaded first goes into the EverDrive PRO chosen in Settings > Options.
auto makeRamCartPak(u32 slot, const std::vector<u8>& launcher, string& cartFile, const string& launcherPath, s32 forceType) -> std::shared_ptr<vfs::directory> {
  if(slot < 1 || slot > 9) slot = 1;
  const u32 size = 16_MiB;
  u32 type = forceType >= 0 ? (u32)forceType : settings.megadrive.ramCartType;
  cartFile = ramCartLocation(slot, type);
  //two consoles on the link cable have two carts: the second window keeps a file of its own
  if(ares::MegaDrive::linkCableSide() == 2) cartFile = {cartFile.trimRight(".ram", 1L), " (link cable, console 2).ram"};
  auto ramCart = std::make_shared<vfs::directory>();
  const bool everdrive = type == 1 || type == 2;
  ramCart->setAttribute("title", type == 2 ? "Mega EverDrive X7" : type == 1 ? "Mega EverDrive PRO" : "RAM Cart");
  if(everdrive) {
    ramCart->setAttribute("everdrive", true);  //the extended SSF mapper, as EDBOOT leaves it
    ramCart->setAttribute("everdriveModel", type == 2 ? "x7" : "pro");   //(the board's model and its SD card controller)
    if(settings.megadrive.sdCard) ramCart->setAttribute("sdcard", settings.megadrive.sdCard);
  }
  ramCart->setAttribute("region", "NTSC-U, NTSC-J, PAL");
  ramCart->setAttribute("bootable", false);  //no CART_IN: the disc boots
  ramCart->setAttribute("mega32x", true);
  ramCart->setAttribute("ramcart", true);
  ramCart->setAttribute("size", size);
  ramCart->setAttribute("writeProtect", settings.megadrive.ramCartWriteProtect);
  if(everdrive && launcher.size() >= 0x200) {
    //the cartridge boot: the launcher ROM (EDCD.32X) boots from the EverDrive first, starts the Sega CD
    //itself and hands over to the disc's boot stack - what the console does (CD32X BootCamp docs/12)
    ramCart->setAttribute("bootable", true);  //CART_IN asserted: the launcher boots
    ramCart->append("program.rom", launcher);
    //the cart's FPGA configuration: mega-pro.rbf in the launcher's folder, as the EverDrive menu loads it
    //(ares/md/cartridge/board/everdrive-pro.cpp identifyRbf)
    if(launcherPath) {
      string dir = Location::path(launcherPath);
      if(auto rbf = file::read({dir, "mega-pro.rbf"}); !rbf.empty()) {
        ramCart->append("mega-pro.rbf", rbf);
        if(auto side = file::read({dir, "mega-pro.rbf.ares"}); !side.empty()) ramCart->append("mega-pro.rbf.ares", side);
      }
      //MD+: a .cue of the same name beside it - the EverDrive's OS turns MD+ on (everdrive-pro.cpp, mdp.hpp)
      string cue{dir, Location::prefix(launcherPath), ".cue"};
      if(file::exists(cue)) ramCart->setAttribute("mdpCue", cue);
    }
  }
  if(netplay.active() || netplay.starting) cartFile = {};   //over a network: blank on both computers, and not kept
  std::vector<u8> memory(size, 0xff);
  auto existing = cartFile ? file::read(cartFile) : std::vector<u8>{};
  if(!existing.empty()) memcpy(memory.data(), existing.data(), min(existing.size(), memory.size()));
  ramCart->append("ram.cart", memory);
  return ramCart;
}

auto saveRamCartPak(std::shared_ptr<vfs::directory> ramCart, const string& cartFile) -> void {
  if(!ramCart || !cartFile) return;
  if(auto fp = ramCart->read("ram.cart")) {
    file::write(cartFile, {fp->data(), fp->size()});
  }
}

//the 16 MB cart `slot` (1-9), with the launcher from Settings > Options
auto MegaCD32X::makeRamCart(u32 slot) -> void {
  std::vector<u8> launcher;
  if(settings.megadrive.ramCartType >= 1 && settings.megadrive.ramCartLauncher) {
    launcher = file::read(settings.megadrive.ramCartLauncher);
  }
  ramCart = makeRamCartPak(slot, launcher, ramCartFile, settings.megadrive.ramCartLauncher, -1);
}

auto MegaCD32X::saveRamCart() -> void {
  saveRamCartPak(ramCart, ramCartFile);
}

MegaCD32X::MegaCD32X() {
  manufacturer = "Sega";
  name = "Mega CD 32X";

  for(auto id : range(2)) {
    InputPort port{string{"Controller Port ", 1 + id}};

  { InputDevice device{"Fighting Pad"};
    device.digital("Up",    virtualPorts[id].pad.up);
    device.digital("Down",  virtualPorts[id].pad.down);
    device.digital("Left",  virtualPorts[id].pad.left);
    device.digital("Right", virtualPorts[id].pad.right);
    device.digital("A",     virtualPorts[id].pad.west);
    device.digital("B",     virtualPorts[id].pad.south);
    device.digital("C",     virtualPorts[id].pad.east);
    device.digital("X",     virtualPorts[id].pad.l_bumper);
    device.digital("Y",     virtualPorts[id].pad.north);
    device.digital("Z",     virtualPorts[id].pad.r_bumper);
    device.digital("Mode",  virtualPorts[id].pad.select);
    device.digital("Start", virtualPorts[id].pad.start);
    port.append(device); }

  { InputDevice device{"Mega Mouse"};
    device.relative("X",      virtualPorts[id].mouse.x);
    device.relative("Y",      virtualPorts[id].mouse.y);
    device.digital ("Left",   virtualPorts[id].mouse.left);
    device.digital ("Right",  virtualPorts[id].mouse.right);
    device.digital ("Middle", virtualPorts[id].mouse.middle);
    device.digital ("Start",  virtualPorts[id].mouse.extra);
    port.append(device); }

    ports.push_back(port);
  }
}

auto MegaCD32X::load() -> LoadResult {
  ares::MegaDrive::option("Link Cable", settings.megadrive.linkCable);  //(first: which console this window is)
  game = mia::Medium::create("Mega CD");
  string location = Emulator::load(game, configuration.game);
  if(!location) return noFileSelected;
  LoadResult result = game->load(location);
  if(result != successful) return result;

  auto region = Emulator::region();
  //if statements below are ordered by lowest to highest priority
  if(region == "PAL"   ) regionID = 2;
  if(region == "NTSC-J") regionID = 1;
  if(region == "NTSC-U") regionID = 0;

  //use Mega CD firmware settings
  std::vector<Firmware> firmware;
  for(auto& emulator : emulators) {
    if(emulator->name == "Mega CD") firmware = emulator->firmware;
  }
  if(firmware.empty()) return otherError;  //should never occur

  system = mia::System::create("Mega CD 32X");
  result = system->load(firmware[regionID].location);
  if(result != successful) {
    result.firmwareSystemName = "Mega CD";
    result.firmwareType = firmware[regionID].type;
    result.firmwareRegion = firmware[regionID].region;
    result.result = noFirmware;
    return result;
  }

  ares::MegaDrive::option("Recompiler", !settings.general.forceInterpreter);
  ares::MegaDrive::option("32X Timing", settings.megadrive.realHardwareTiming ? "console" : "off");

  ramCart.reset();
  ramCartFile = {};
  //the cart chosen in Settings > Options
  if(settings.megadrive.ramCart) makeRamCart(settings.megadrive.ramCartSlot);

  if(!ares::MegaDrive::load(root, {"[Sega] Mega CD 32X (", region, ")"})) return otherError;

  if(auto port = root->find<ares::Node::Port>("Cartridge Slot")) {
    port->allocate();
    port->connect();
  }

  if(auto port = root->find<ares::Node::Port>("Mega CD/Disc Tray")) {
    port->allocate();
    port->connect();
  }

  if(auto port = root->find<ares::Node::Port>("Controller Port 1")) {
    port->allocate("Fighting Pad");
    port->connect();
  }

  if(auto port = root->find<ares::Node::Port>("Controller Port 2")) {
    if(game->pak->attribute("serial").beginsWith("GM T-16201F")) {
      // CORPSE KILLER 32X (U) -- GM T-16201F-00
      // CORPSE KILLER 32X (E) -- GM T-16201F-50
      // Gamepad in controller port 2 breaks input polling, so leave it disconnected.
      // No supported lightgun devices are currently emulated (Sega Menacer, ALG GameGun).
    } else {
      port->allocate("Fighting Pad");
      port->connect();
    }
  }

  discTrayTimer = Timer{};

  return successful;
}


auto MegaCD32X::load(Menu menu) -> void {
  MenuItem changeDisc{&menu};
  changeDisc.setIcon(Icon::Device::Optical);
  changeDisc.setText("Change Disc").onActivate([&] {
    Program::Guard guard;
    save();
    auto tray = root->find<ares::Node::Port>("Mega CD/Disc Tray");
    tray->disconnect();

    if(game->load(Emulator::load(game, configuration.game)) != successful) {
      return;
    }

    //give the emulator core a few seconds to notice an empty drive state before reconnecting
    discTrayTimer->onActivate([&] {
      Program::Guard guard;
      discTrayTimer->setEnabled(false);
      auto tray = root->find<ares::Node::Port>("Mega CD/Disc Tray");
      tray->allocate();
      tray->connect();
    }).setInterval(3000).setEnabled();
  });
}

auto MegaCD32X::unload() -> void {
  Emulator::unload();  //calls save(), which writes the RAM cart
  discTrayTimer.reset();
  ramCart.reset();
  ramCartFile = {};
}

auto MegaCD32X::save() -> bool {
  root->save();  //the RAM cart board copies its SRAM into the pak here
  system->save(game->location);
  game->save(game->location);
  saveRamCart();
  return true;
}

auto MegaCD32X::pak(ares::Node::Object node) -> std::shared_ptr<vfs::directory> {
  if(node->name() == "Mega Drive") return system->pak;
  if(node->name() == "Mega CD Disc") return game->pak;
  if(node->name() == "Mega Drive Cartridge") return ramCart;
  return {};
}
