//The Mega EverDrive X7's SD card from the game side (the X series: X3, X5, X7): the card's SPI lines in the I/O block at
//0xA130E2-0xA130E7, no MCU and no file system - the game speaks SPI to the card and reads FAT itself.
//
//UNPROVEN. Only the X7's mapper and the I/O block's idle values have been measured on a console (SDCard-DeepStorage
//xseries/x7probe, runs 7A07 / 7A08, 22 Dec 2026: E4 = 0x400D and E6 = 0x0001 with RV = 1, the registers silent with
//RV = 0). The register map below is the public notes' (blog-5et Feb 2025, Sonic Retro Apr 2024: E2 the data register,
//"word sized data to the SD card", E4 status, high byte 0x40 with an SDHC card, E6 configuration, bit 0 USB) completed
//with krikzz's SPI bits from his other carts (the Master EverDrive's CFG_SPI_SS / CFG_SPI_FULL_SPEED, the EverDrive 64's
//SPI_CFG_RD / 1BIT). Everything marked "assumed" waits for the X7's SD probe; change it here, in one place, when that
//probe has run. A green run in ares is never a console pass.
//
//  0xA130E2  data (word). A write sends a byte to the card - D0-D7 (a byte write to 0xA130E3, or a word write) - or,
//            with the 16-bit bit set, two bytes (D15-D8 first). A read gives what came back: D0-D7, or both bytes.
//            With the read bit set, a read of the register itself first sends 0xFF (or 0xFFFF), so a block can be read
//            with a plain move loop. (assumed)
//  0xA130E4  status (read). 0x40xx with an SDHC card (as measured: 0x400D idle); bit 0 set: the SPI is not busy -
//            always, a transfer here takes no time. (bit 0 assumed)
//  0xA130E6  configuration (read / write). Bit 0 USB (measured 0x0001 after the menu; the USB is not modelled),
//            bit 1 SS (assumed: set = the card NOT selected, the line high, as krikzz's SPI_SS on his other carts),
//            bit 2 SPI full speed (assumed; no effect here), bit 3 16-bit transfers (assumed), bit 4 read mode (assumed).
//
//The card: an SdImage (a raw image file, or a folder made into a FAT32 volume), from the cart's "sdcard" attribute
//(headless --sdcard, desktop Settings > Options) or ARES_SD. ARES_SD_LOG=1 prints the card's commands; ARES_X7_LOG=1
//every register access.
struct X7Sd {
  SdImage image;
  SpiSd card;
  u16 cfg = 0x0001;                          //as measured after the X7's menu
  u16 last = 0xffff;                         //what came back
  bool log = false;

  static constexpr u16 CfgUsb = 1 << 0, CfgSs = 1 << 1, CfgFull = 1 << 2, Cfg16 = 1 << 3, CfgRead = 1 << 4;

  auto load(const std::string& path) -> bool {
    log = getenv("ARES_X7_LOG") != nullptr;
    card.log = getenv("ARES_SD_LOG") != nullptr;
    card.card = &image;
    bool ok = image.open(path);
    if(ok) printf("[X7 SD] the card: %s (%s, %llu sectors)\n", path.c_str(), image.folder ? "a folder as a FAT32 volume" : "an image",
                  (unsigned long long)image.sectors());
    else if(!path.empty()) printf("[X7 SD] %s: no card there - the slot is empty\n", path.c_str());
    return ok;
  }

  auto power() -> void { cfg = 0x0001; last = 0xffff; card.reset(); apply(); }
  auto apply() -> void { card.select(!(cfg & CfgSs)); }

  auto xfer(u16 v) -> u16 {
    if(cfg & Cfg16) { u8 h = card.transfer(v >> 8), l = card.transfer(v & 0xff); return h << 8 | l; }
    return 0xff00 | card.transfer(v & 0xff);
  }

  auto owns(u32 address) const -> bool { return address >= 0xa130e2 && address <= 0xa130e7; }

  auto readIO(u32 address, n16 data) -> n16 {
    n16 v = data;
    switch(address & 0xe) {
    case 0x2: v = (cfg & CfgRead) ? (last = xfer(0xffff)) : last; break;
    case 0x4: v = (image.sectors() ? 0x4000 : 0x0000) | 0x000d; break;
    case 0x6: v = cfg; break;
    }
    if(log) printf("[X7] r %06x -> %04x\n", address, (u32)v);
    return v;
  }

  auto writeIO(u32 address, n1 upper, n1 lower, n16 data) -> void {
    if(log) printf("[X7] w %06x %04x %d%d\n", address, (u32)data, (int)upper, (int)lower);
    switch(address & 0xe) {
    case 0x2:
      if(cfg & Cfg16) last = xfer(data);
      else last = xfer(lower ? (u16)(data & 0xff) : (u16)(data >> 8));
      break;
    case 0x6: cfg = data; apply(); break;
    }
  }
};
