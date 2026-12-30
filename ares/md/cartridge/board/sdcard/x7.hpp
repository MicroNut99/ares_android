//The Mega EverDrive X7's SD card from the game side: the card's SPI port in the I/O block at 0xA130E0-0xA130E7, no MCU
//and no file system - the game speaks SPI to the card and reads FAT itself.
//
//PROVEN on the console (the owner's X7, 22 Dec 2026: SDCard-DeepStorage xseries/x7sd, run 5D06): krikzz's register map
//(extended_ssf-v2.txt and his ssf-ex sample), a FAT32 SDHC card started, files found, read with CMD18 in both modes and
//their sums right - 202 KB/s in the 16-bit auto-read mode, 103 KB/s a byte at a time. (v1.18 had a map from public notes,
//0xA130E2 data and other configuration bits: wrong, replaced here.) Writing (CMD24) is modelled, not yet run on the console.
//
//  0xA130E0  data. A write clocks one byte (D0-D7) out to the card and latches the byte that came back; a read gives it.
//            With configuration bits 1 + 2 (16-bit auto-read) a read gives the latched word (the first byte in D15-D8)
//            and fetches the next two bytes: the first read after the mode is turned on is a dummy, and by the time a
//            sector's 256 words are read the mode has taken its CRC. A write in that mode is a fault ([X7SD TRAP]).
//            With bit 1 alone (16-bit) a write clocks a word out and in, a read gives the word (the X5 on the console, 29 Dec
//            2026: x5probe, read right that way; writing data that way: SDCard-DeepStorage writeprobe, not run there yet).
//  0xA130E4  status (read): 0x400D on the console.
//  0xA130E6  configuration. Bit 0: 1 = the card not selected; bits 1 + 2: 16-bit auto-read. Read back 0x0001 at the start.
//
//The block answers with RV = 1 only (everdrive-pro.cpp). No time is modelled: a transfer here is instant, so a speed
//measured in ares says nothing about the console's.
//
//The card: an SdImage (a raw image file, or a folder made into a FAT32 volume), from the cart's "sdcard" attribute
//(headless --sdcard, desktop Settings > Options) or ARES_SD. ARES_SD_LOG=1 prints the card's commands; ARES_X7_LOG=1
//every register access.
struct X7Sd {
  SdImage image;
  SpiSd card;
  u16 cfg = 0x0001;
  u16 last = 0x00ff;                         //the byte that came back
  u16 latch = 0xffff;                        //auto-read: the word the next read gives
  bool log = false;

  static constexpr u16 CfgOff = 1 << 0, CfgAuto = 3 << 1;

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

  auto power() -> void { cfg = 0x0001; last = 0x00ff; latch = 0xffff; card.reset(); apply(); }
  auto apply() -> void { card.select(!(cfg & CfgOff)); }
  auto autoRead() const -> bool { return (cfg & CfgAuto) == CfgAuto; }

  auto owns(u32 address) const -> bool { return address >= 0xa130e0 && address <= 0xa130e7; }

  auto readIO(u32 address, n16 data) -> n16 {
    n16 v = data;
    switch(address & 0xe) {
    case 0x0:
      if((cfg & CfgAuto) == 1 << 1) v = latch;
      else if(autoRead()) { v = latch; u8 h = card.transfer(0xff), l = card.transfer(0xff); latch = h << 8 | l; }
      else v = last;
      break;
    case 0x4: v = (image.sectors() ? 0x4000 : 0x0000) | 0x000d; break;   //(without a card: assumed)
    case 0x6: v = cfg; break;
    }
    if(log) printf("[X7] r %06x -> %04x\n", address, (u32)v);
    return v;
  }

  auto writeIO(u32 address, n1 upper, n1 lower, n16 data) -> void {
    if(log) printf("[X7] w %06x %04x %d%d\n", address, (u32)data, (int)upper, (int)lower);
    switch(address & 0xe) {
    case 0x0:
      if((cfg & CfgAuto) == 1 << 1) {   //the 16-bit mode alone: a write clocks a word, high byte first; a read gives the word back
        u8 h = card.transfer(data >> 8), l = card.transfer(data); latch = h << 8 | l; break;
      }
      if(autoRead()) { static u32 n; if(n++ < 4) fprintf(stderr, "[X7SD TRAP] a write to 0xA130E0 in the auto-read mode\n"); }
      last = card.transfer(data & 0xff);
      break;
    case 0x6: cfg = data; apply(); break;
    }
  }
};
