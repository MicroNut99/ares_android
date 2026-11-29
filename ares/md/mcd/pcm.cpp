//Ricoh RF5C164

auto MCD::PCM::load(Node::Object parent) -> void {
  stream = parent->append<Node::Audio::Stream>("PCM");
  stream->setChannels(2);
  stream->setFrequency(12'500'000 / 384.0);

  ram.allocate(64_KiB);
}

auto MCD::PCM::unload(Node::Object parent) -> void {
  parent->remove(stream);
  stream.reset();

  ram.reset();
}

extern "C" { u64 aresPcmRawSamples = 0; }   //DIAG (Sapphire docs/54): samples written to ARES_PCM_RAW so far

auto MCD::PCM::clock() -> void {
  s32 left  = 0;
  s32 right = 0;

  if(io.enable)
  for(auto& channel : channels) {
    if(!channel.enable) continue;
    s32 data = ram[channel.address >> 11];
    if(data == 0xff) {  //loop?
      channel.address = channel.loop << 11;
      data = ram[channel.loop];
      if(data == 0xff) continue;  //infinite loop; does not output any sound
    } else {
      channel.address += channel.step;
    }
    if(data & 0x80) {
      data = +(data & 0x7f);
    } else {
      data = -(data & 0x7f);
    }
    left  += data * channel.envelope * n4(channel.pan >> 0) >> 5;
    right += data * channel.envelope * n4(channel.pan >> 4) >> 5;
  }

  //clamp to 10-bit DAC output rate
  left  = sclamp<16>(left ) >> 2 & ~15;
  right = sclamp<16>(right) >> 2 & ~15;
  { static int on = -1; static FILE* f; if(on < 0) { auto e = getenv("ARES_PCM_RAW"); on = e != nullptr; if(on) f = fopen(e, "wb"); }   //DIAG (Sapphire docs/54): the PCM chip alone, raw s16 mono, 32,552 Hz
    if(on && f) { s16 v = (left + right) / 2; fwrite(&v, 2, 1, f); aresPcmRawSamples++; } }
  stream->frame(left / 32768.0, right / 32768.0);
}

auto MCD::PCM::read(n13 address, n8 data) -> n8 {
  if(address >= 0x1000 && address <= 0x1fff) {
    data = ram[io.bank << 12 | (n12)address];
    return data;
  }

  if(address >= 0x0010 && address <= 0x001f) {
    auto& channel = channels[address >> 1 & 7];
    n16 offset = channel.address >> 11;
    data = offset.byte(address & 1);
    return data;
  }

  return data = 0xff;
}

auto MCD::PCM::write(n13 address, n8 data) -> void {
  { static int on = -1; static FILE* f; if(on < 0) { auto e = getenv("ARES_PCM_REGLOG"); on = e != nullptr; if(on) f = fopen(e, "wb"); }   //DIAG (Sapphire docs/55): every write to the chip - u32 the capture's sample count, u16 address, u8 data, u8 the channel selected
    if(on && f && address < 0x1000) { u32 t = (u32)aresPcmRawSamples; u16 a = address; u8 d = data, c = io.channel; fwrite(&t, 4, 1, f); fwrite(&a, 2, 1, f); fwrite(&d, 1, 1, f); fwrite(&c, 1, 1, f); } }
  if(address >= 0x1000 && address <= 0x1fff) {
    ram[io.bank << 12 | (n12)address] = data;
    return;
  }

  auto& channel = channels[io.channel];

  switch(address) {

  case 0x0: {  //ENV
    channel.envelope = data;
  } break;

  case 0x1: {  //PAN
    channel.pan = data;
  } break;

  case 0x2: {  //FDL
    channel.step.byte(0) = data;
  } break;

  case 0x3: {  //FDH
    channel.step.byte(1) = data;
  } break;

  case 0x4: {  //LSL
    channel.loop.byte(0) = data;
  } break;

  case 0x5: {  //LSH
    channel.loop.byte(1) = data;
  } break;

  case 0x6: {  //ST
    channel.start = data;
    if(!channel.enable) channel.address = channel.start << 8 << 11;
  } break;

  case 0x7: {  //CTRL
    if(data.bit(6)) {
      io.channel = data.bit(0,2);
    } else {
      io.bank = data.bit(0,3);
    }
    io.enable = data.bit(7);
  } break;

  case 0x8: {  //ONOFF
    //ARES_PCM_LOG=1: every channel switched on, with its start page, step and envelope (is a game's effect asked
    //for at all? - OutRun CD32X's console run of 13 Nov had no effects)
    static const bool pcmLog = getenv("ARES_PCM_LOG") != nullptr;
    static u32 pcmOn = 0;
    u32 ch = 0;
    for(auto& channel : channels) {
      bool was = channel.enable;
      channel.enable = !(data & 1); data >>= 1;
      if(!channel.enable) channel.address = channel.start << 8 << 11;
      if(pcmLog && channel.enable && !was && pcmOn++ < 200)
        fprintf(stderr, "[pcm] channel %u on: start page %02x, step %04x, envelope %u, pan %02x, sound %s\n",
                ch, (u32)channel.start, (u32)channel.step, (u32)channel.envelope, (u32)channel.pan, io.enable ? "on" : "OFF");
      ch++;
    }
  } break;

  }
}

auto MCD::PCM::power(bool reset) -> void {
  ram.fill(0x00);
  io = {};
  for(auto& channel : channels) channel = {};
}
