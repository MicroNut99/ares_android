//An SD card in SPI mode (the SD Association's Physical Layer Simplified Specification, chapter 7), on an SdImage: what a
//controller that hands the 68000 the card's SPI lines (the Mega EverDrive X series, sdcard/x7.hpp) talks to. SDHC
//(block addressing), version 2. Commands: 0 GO_IDLE, 8 SEND_IF_COND, 9 SEND_CSD, 10 SEND_CID, 12 STOP, 13 SEND_STATUS,
//16 SET_BLOCKLEN, 17 / 18 READ_SINGLE / MULTIPLE, 24 / 25 WRITE_BLOCK / MULTIPLE, 55 APP_CMD, 58 READ_OCR; ACMD 41
//(ready at the second), ACMD 13, 23. CRCs are not checked (CMD0 and CMD8 are answered whatever their CRC). One byte of
//0xFF before each response (Ncr = 1). Instant: no busy time beyond one 0x00 byte after a written block.
//ARES_SD_LOG=1 prints each command.

struct SpiSd {
  SdImage* card = nullptr;
  bool selected = false;
  bool idle = true, app = false;
  u32 acmd41 = 0;
  u8 cmd[6] = {}; u32 cmdN = 0;
  std::deque<u8> out;                        //bytes the card will send
  enum class Mode { Command, ReadMulti, WriteWait, WriteData } mode = Mode::Command;
  bool multiWrite = false;
  u64 lba = 0;
  std::vector<u8> wbuf; u32 wNeed = 0;
  u64 reads = 0, writes = 0;
  bool log = false;

  auto reset() -> void { selected = false; idle = true; app = false; acmd41 = 0; cmdN = 0; out.clear(); mode = Mode::Command; }

  auto select(bool s) -> void {
    if(s == selected) return;
    selected = s;
    if(!s) { cmdN = 0; if(mode == Mode::ReadMulti) mode = Mode::Command; out.clear(); }
  }

  auto block(u64 n, u32 len = 512) -> void {   //a data block: the start token, the bytes, the CRC
    u8 b[512] = {};
    if(card && len == 512) card->read(n, b);
    out.push_back(0xff); out.push_back(0xfe);
    for(u32 i = 0; i < len; i++) out.push_back(b[i]);
    out.push_back(0xff); out.push_back(0xff);
    reads++;
  }

  auto r1() -> u8 { return idle ? 0x01 : 0x00; }

  auto command() -> void {
    u8 c = cmd[0] & 0x3f;
    u32 arg = cmd[1] << 24 | cmd[2] << 16 | cmd[3] << 8 | cmd[4];
    bool a = app; app = false;
    if(log) printf("[sd] %s%u %08x\n", a ? "ACMD" : "CMD", c, arg);
    out.clear(); out.push_back(0xff);        //Ncr
    if(!card || !card->sectors()) { out.push_back(0x04 | 0x01); return; }   //(no card: an illegal command)
    if(a) switch(c) {
      case 41: if(++acmd41 >= 2) idle = false; out.push_back(r1()); return;
      case 13: out.push_back(r1()); out.push_back(0); block(0, 64); return;   //(the SD status: 64 bytes, zeros)
      case 23: out.push_back(r1()); return;
      default: break;
    }
    switch(c) {
    case 0: idle = true; acmd41 = 0; mode = Mode::Command; out.push_back(0x01); return;
    case 8: out.push_back(r1()); out.push_back(0); out.push_back(0); out.push_back(arg >> 8 & 0x0f); out.push_back(arg & 0xff); return;
    case 58: out.push_back(r1()); out.push_back(idle ? 0x40 : 0xc0); out.push_back(0xff); out.push_back(0x80); out.push_back(0x00); return;
    case 55: app = true; out.push_back(r1()); return;
    case 16: out.push_back(r1()); return;
    case 13: out.push_back(r1()); out.push_back(0x00); return;
    case 9: case 10: {
      out.push_back(r1()); out.push_back(0xff); out.push_back(0xfe);
      u8 r[16] = {};
      if(c == 9) {                           //CSD version 2.0: C_SIZE in 512 KB units
        u32 cs = (u32)(card->sectors() / 1024); if(cs) cs--;
        r[0] = 0x40; r[1] = 0x0e; r[3] = 0x32; r[4] = 0x5b; r[5] = 0x59; r[7] = cs >> 16 & 0x3f; r[8] = cs >> 8; r[9] = cs;
        r[10] = 0x7f; r[11] = 0x80; r[12] = 0x0a; r[13] = 0x40; r[14] = 0x00; r[15] = 0x01;
      } else {                               //CID: "ares"
        r[0] = 0x00; r[1] = 'A'; r[2] = 'R'; memcpy(r + 3, "ARESD", 5); r[8] = 0x10; r[15] = 0x01;
      }
      for(u8 b : r) out.push_back(b);
      out.push_back(0xff); out.push_back(0xff); return;
    }
    case 17: out.push_back(r1()); if(idle) return; block(arg); return;
    case 18: out.push_back(r1()); if(idle) return; lba = arg; mode = Mode::ReadMulti; block(lba++); return;
    case 12: mode = Mode::Command; out.push_back(0xff); out.push_back(r1()); out.push_back(0x00); return;   //(a stuff byte, R1b)
    case 24: case 25:
      out.push_back(r1()); if(idle) return;
      lba = arg; multiWrite = c == 25; mode = Mode::WriteWait; return;
    default: out.push_back(r1() | 0x04); return;
    }
  }

  auto transfer(u8 mosi) -> u8 {             //one byte each way
    if(!selected) return 0xff;
    u8 miso = 0xff;
    if(!out.empty()) { miso = out.front(); out.pop_front(); }
    else if(mode == Mode::ReadMulti) { block(lba++); miso = out.front(); out.pop_front(); }

    switch(mode) {
    case Mode::WriteWait:
      if(mosi == 0xfe || (multiWrite && mosi == 0xfc)) { mode = Mode::WriteData; wbuf.clear(); wNeed = 512 + 2; }
      else if(multiWrite && mosi == 0xfd) { mode = Mode::Command; out.push_back(0x00); out.push_back(0xff); }   //(stop: busy a byte)
      return miso;
    case Mode::WriteData:
      wbuf.push_back(mosi);
      if(wbuf.size() == wNeed) {
        if(card) card->write(lba, wbuf.data()); writes++;
        if(log) printf("[sd] wrote block %llu\n", (unsigned long long)lba);
        lba++;
        out.push_back(0x05); out.push_back(0x00); out.push_back(0xff);   //accepted, busy, done
        mode = multiWrite ? Mode::WriteWait : Mode::Command;
      }
      return miso;
    case Mode::ReadMulti:
      if(cmdN == 0 && (mosi & 0xc0) == 0x40) { cmd[cmdN++] = mosi; }   //(CMD12 while the blocks run)
      else if(cmdN) { cmd[cmdN++] = mosi; if(cmdN == 6) { cmdN = 0; if((cmd[0] & 0x3f) == 12) { mode = Mode::Command; command(); } } }
      return miso;
    case Mode::Command:
      if(cmdN == 0 && (mosi & 0xc0) != 0x40) return miso;   //(0xFF between commands)
      cmd[cmdN++] = mosi;
      if(cmdN == 6) { cmdN = 0; command(); }
      return miso;
    }
    return miso;
  }
};
