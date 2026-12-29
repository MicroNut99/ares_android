auto OptionSettings::construct() -> void {
  setCollapsible();
  setVisible(false);

  commonSettingsLabel.setText("Emulator Options").setFont(Font().setBold());

  rewind.setText("Rewind").setChecked(settings.general.rewind).onToggle([&] {
    settings.general.rewind = rewind.checked();
    program.rewindReset();
  }).doToggle();
  rewindLayout.setAlignment(1).setPadding(12_sx, 0);
    rewindHint.setText("Allows you to reverse time via the rewind hotkey").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  runAhead.setText("Run-Ahead").setEnabled(co_serializable()).setChecked(settings.general.runAhead && co_serializable()).onToggle([&] {
    settings.general.runAhead = runAhead.checked() && co_serializable();
    program.runAheadUpdate();
  });
  runAheadLayout.setAlignment(1).setPadding(12_sx, 0);
    runAheadHint.setText("Removes one frame of input lag, but doubles system requirements").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  autoSaveMemory.setText("Auto-Save Memory Periodically").setChecked(settings.general.autoSaveMemory).onToggle([&] {
    settings.general.autoSaveMemory = autoSaveMemory.checked();
  });
  autoSaveMemoryLayout.setAlignment(1).setPadding(12_sx, 0);
    autoSaveMemoryHint.setText("Helps safeguard game saves from being lost").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  homebrewMode.setText("Homebrew Development Mode").setChecked(settings.general.homebrewMode).onToggle([&] {
    settings.general.homebrewMode = homebrewMode.checked();
  });
  homebrewModeLayout.setAlignment(1).setPadding(12_sx, 0);
    homebrewModeHint.setText("Activate system-specific features to help homebrew developers").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  forceInterpreter.setText("Force Interpreter").setChecked(settings.general.forceInterpreter).onToggle([&] {
    settings.general.forceInterpreter = forceInterpreter.checked();
  });
  forceInterpreterLayout.setAlignment(1).setPadding(12_sx, 0);
    forceInterpreterHint.setText("(Slow) Enable interpreter for systems that default to a recompiler").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  noFilePromptOption.setText("Disable requests for loading additional media").setChecked(settings.general.noFilePrompt).onToggle([&] {
    settings.general.noFilePrompt = noFilePromptOption.checked();
    
  });
  noFilePromptLayout.setAlignment(1).setPadding(12_sx, 0);
    noFilePromptHint.setText("Suppress secondary media file load prompts").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  nintendo64SettingsLabel.setText("Nintendo 64 Settings").setFont(Font().setBold());

  nintendo64ExpansionPakOption.setText("4MB Expansion Pak").setChecked(settings.nintendo64.expansionPak).onToggle([&] {
    settings.nintendo64.expansionPak = nintendo64ExpansionPakOption.checked();
  });
  nintendo64ExpansionPakLayout.setAlignment(1).setPadding(12_sx, 0);
    nintendo64ExpansionPakHint.setText("Enable/Disable the 4MB Expansion Pak").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  for(auto& opt : array<string[4]>{"32KiB (Default)", "128KiB (Datel 1Meg)", "512KiB (Datel 4Meg)", "1984KiB (Maximum)"}) {
    ComboButtonItem item{&nintendo64ControllerPakBankOption};
    item.setText(opt);
    if (opt == settings.nintendo64.controllerPakBankString) {
      item.setSelected();

      if (opt == "32KiB (Default)") {
        settings.nintendo64.controllerPakBankCount = 1;
      } else if (opt == "128KiB (Datel 1Meg)") {
        settings.nintendo64.controllerPakBankCount = 4;
      } else if (opt == "512KiB (Datel 4Meg)") {
        settings.nintendo64.controllerPakBankCount = 16;
      } else if (opt == "1984KiB (Maximum)") {
        settings.nintendo64.controllerPakBankCount = 62;
      }
    }
  }
  nintendo64ControllerPakBankOption.onChange([&] {
    auto idx = nintendo64ControllerPakBankOption.selected();
    auto value = idx.text();
    if (value != settings.nintendo64.controllerPakBankString) {
      settings.nintendo64.controllerPakBankString = value;
      
      if (value == "32KiB (Default)") {
        settings.nintendo64.controllerPakBankCount = 1;
      } else if (value == "128KiB (Datel 1Meg)") {
        settings.nintendo64.controllerPakBankCount = 4;
      } else if (value == "512KiB (Datel 4Meg)") {
        settings.nintendo64.controllerPakBankCount = 16;
      } else if (value == "1984KiB (Maximum)") {
        settings.nintendo64.controllerPakBankCount = 62;
      }
    }
  });
  nintendo64ControllerPakBankLayout.setAlignment(1).setPadding(12_sx, 0);
    nintendo64ControllerPakBankLabel.setText("Controller Pak Size:");
    nintendo64ControllerPakBankHint.setText("Sets the size of a newly created Controller Pak's available memory").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  gameBoyAdvanceSettingsLabel.setText("Game Boy Advance Settings").setFont(Font().setBold());

  gameBoyPlayerOption.setText("Game Boy Player").setChecked(settings.gameBoyAdvance.player).onToggle([&] {
    settings.gameBoyAdvance.player = gameBoyPlayerOption.checked();
  });
  gameBoyPlayerLayout.setAlignment(1).setPadding(12_sx, 0);
    gameBoyPlayerHint.setText("Enable/Disable Game Boy Player rumble").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  megaDriveSettingsLabel.setText("Mega Drive Settings").setFont(Font().setBold());

  megaDriveTmssOption.setText("TMSS Boot Rom").setChecked(settings.megadrive.tmss).onToggle([&] {
    settings.megadrive.tmss = megaDriveTmssOption.checked();
  });
  megaDriveTmssLayout.setAlignment(1).setPadding(12_sx, 0);
    megaDriveTmssHint.setText("Enable/Disable the TMSS Boot Rom at system initialization").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  megaDriveRamCartOption.setText("Mega CD 32X: RAM cart").setChecked(settings.megadrive.ramCart).onToggle([&] {
    settings.megadrive.ramCart = megaDriveRamCartOption.checked();
  });
  { ComboButtonItem item{&megaDriveRamCartTypeOption};
    item.setText("16MB-PCB-CD32X");
    item.setAttribute("type", string{0}); }
  { ComboButtonItem item{&megaDriveRamCartTypeOption};
    item.setText("Mega EverDrive PRO");
    item.setAttribute("type", string{1}); }
  { ComboButtonItem item{&megaDriveRamCartTypeOption};
    item.setText("Mega EverDrive X7");
    item.setAttribute("type", string{2}); }
  megaDriveRamCartTypeOption.onChange([&] {
    settings.megadrive.ramCartType = megaDriveRamCartTypeOption.selected().attribute("type").natural();
    refreshRamCart();
  });
  for(u32 slot : range(1, 10)) {
    ComboButtonItem item{&megaDriveRamCartSlotOption};
    item.setAttribute("slot", string{slot});
  }
  refreshRamCart();
  megaDriveRamCartSlotOption.onChange([&] {
    settings.megadrive.ramCartSlot = megaDriveRamCartSlotOption.selected().attribute("slot").natural();
  });
  megaDriveRamCartCreate.setText("Create").onActivate([&] {
    u32 slot = settings.megadrive.ramCartSlot;
    if(slot < 1 || slot > 9) slot = 1;
    if(emulator && emulator->name == "Mega CD 32X") {
      MessageDialog().setTitle("RAM Cart").setText("Close the Mega CD 32X game first: it is using a RAM cart.")
        .setAlignment(settingsWindow).information();
      return;
    }
    string location = ramCartLocation(slot, settings.megadrive.ramCartType);
    if(file::exists(location)) {
      auto choice = MessageDialog().setTitle("RAM Cart").setText({
        ramCartName(settings.megadrive.ramCartType), " ", slot, " already exists:\n", location, "\n\n",
        "Replace it with a blank cart? Everything in it is lost."
      }).setAlignment(settingsWindow).question({"Replace", "Cancel"});
      if(choice != "Replace") return;
    }
    std::vector<u8> blank(16_MiB, 0xff);
    if(!file::write(location, blank)) {
      MessageDialog().setTitle("RAM Cart").setText({"Could not write ", location}).setAlignment(settingsWindow).error();
      return;
    }
    refreshRamCart();
    MessageDialog().setTitle("RAM Cart").setText({"Created a blank ", ramCartName(settings.megadrive.ramCartType), " ", slot, ":\n", location})
      .setAlignment(settingsWindow).information();
  });
  megaDriveRamCartWriteProtectOption.setText("Write-protect").setChecked(settings.megadrive.ramCartWriteProtect).onToggle([&] {
    settings.megadrive.ramCartWriteProtect = megaDriveRamCartWriteProtectOption.checked();
  });
  megaDriveRamCartLayout.setAlignment(1).setPadding(12_sx, 0);
    megaDriveRamCartHint.setText("16 MB RAM cart for CD32X discs: the paged 16MB-PCB-CD32X, a Mega EverDrive PRO or X7 (the X7: unproven past its mapper). Carts 1-9 are files in Systems. Applies at next load").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  //the link cable: two ares windows, two consoles (ares/md/controller/link-cable.hpp)
  megaDriveLinkOption.setText("Link cable (two ares windows)").setChecked(settings.megadrive.linkCable).onToggle([&] {
    settings.megadrive.linkCable = megaDriveLinkOption.checked();
    #ifdef CORE_MD
    ares::MegaDrive::option("Link Cable", settings.megadrive.linkCable);
    #endif
  });
  megaDriveLinkLayout.setAlignment(1).setPadding(12_sx, 0);
    megaDriveLinkHint.setText("Joins controller port 2 of two ares windows. Tick it in both, then load the game in both. The first window is console 1 (Controller Port 1's controls), the second console 2 (Controller Port 2's controls)").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  //the link cable to another computer (program/netplay.hpp)
  megaDriveNetLabel.setText("Link cable over the network");
  megaDriveNetHost.setText("Host").onActivate([&] { netplay.host(); refreshNet(); });
  megaDriveNetJoin.setText("Join").onActivate([&] {
    settings.megadrive.linkAddress = megaDriveNetAddress.text().strip();
    netplay.join(settings.megadrive.linkAddress);
    refreshNet();
  });
  megaDriveNetAddress.setText(settings.megadrive.linkAddress).setToolTip("The host's address, as its ares shows it");
  megaDriveNetStop.setText("Stop").onActivate([&] { netplay.stop(); refreshNet(); });
  megaDriveNetLayout.setAlignment(1).setPadding(12_sx, 0);
  megaDriveNetStatusLayout.setAlignment(1).setPadding(12_sx, 0);
  megaDriveNetStatus.setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);
  refreshNet();

  //the cartridge boot: a launcher ROM (EDCD.32X) in the EverDrive, booted before the disc, as the console does it
  megaDriveLauncherLabel.setText("EverDrive launcher");
  megaDriveLauncherPath.setEditable(false).setText(settings.megadrive.ramCartLauncher);
  megaDriveLauncherBrowse.setText("Browse ...").onActivate([&] {
    BrowserDialog dialog;
    dialog.setTitle("Select the EverDrive launcher ROM (EDCD.32X)");
    dialog.setPath(settings.megadrive.ramCartLauncher ? Location::path(settings.megadrive.ramCartLauncher) : Path::desktop());
    dialog.setAlignment(settingsWindow);
    dialog.setFilters({"32X ROM|*.32X:*.32x:*.bin:*.BIN", "All|*"});
    if(auto location = program.openFile(dialog)) {
      settings.megadrive.ramCartLauncher = location;
      megaDriveLauncherPath.setText(location);
    }
  });
  megaDriveLauncherClear.setText("Clear").onActivate([&] {
    settings.megadrive.ramCartLauncher = "";
    megaDriveLauncherPath.setText("");
  });
  megaDriveLauncherLayout.setAlignment(1).setPadding(12_sx, 0);
  megaDriveLauncherHintLayout.setAlignment(1).setPadding(12_sx, 0);
    megaDriveLauncherHint.setText("Mega EverDrive PRO or X7: boot this ROM from the cart first (the cartridge boot, EDCD.32X); it starts the Sega CD and the disc. Empty: the disc boots with the cart as a launcher left it. Applies at next load").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);

  //the EverDrive's SD card ("deep SD card storage"): the PRO's MCU reads a folder; the X7's SPI reads a card image, or a
  //folder made into a FAT32 volume (ares/md/cartridge/board/sdcard/sdcard.hpp)
  megaDriveSdLabel.setText("EverDrive SD card");
  megaDriveSdPath.setEditable(false).setText(settings.megadrive.sdCard);
  megaDriveSdFolder.setText("Folder ...").onActivate([&] {
    BrowserDialog dialog;
    dialog.setTitle("Select the folder that is the EverDrive's SD card");
    dialog.setPath(settings.megadrive.sdCard ? settings.megadrive.sdCard : Path::desktop());
    dialog.setAlignment(settingsWindow);
    if(auto location = program.selectFolder(dialog)) {
      settings.megadrive.sdCard = location;
      megaDriveSdPath.setText(location);
    }
  });
  megaDriveSdImage.setText("Image ...").onActivate([&] {
    BrowserDialog dialog;
    dialog.setTitle("Select an SD card image (the X7)");
    dialog.setPath(settings.megadrive.sdCard ? Location::path(settings.megadrive.sdCard) : Path::desktop());
    dialog.setAlignment(settingsWindow);
    dialog.setFilters({"SD card image|*.img:*.IMG:*.bin:*.BIN", "All|*"});
    if(auto location = program.openFile(dialog)) {
      settings.megadrive.sdCard = location;
      megaDriveSdPath.setText(location);
    }
  });
  megaDriveSdClear.setText("Clear").onActivate([&] {
    settings.megadrive.sdCard = "";
    megaDriveSdPath.setText("");
  });
  megaDriveSdLayout.setAlignment(1).setPadding(12_sx, 0);
  megaDriveSdHintLayout.setAlignment(1).setPadding(12_sx, 0);
    megaDriveSdHint.setText("The cart's SD card for games that read their data from it: the PRO's MCU (a folder) or the X7's SPI (an image, or a folder as a FAT32 volume; its writes kept for the session). Empty: no card. Applies at next load").setFont(Font().setSize(7.0)).setForegroundColor(SystemColor::Sublabel);
}

auto OptionSettings::refreshNet() -> void {
  bool off = netplay.state == Netplay::State::Off;
  megaDriveNetHost.setEnabled(off);
  megaDriveNetJoin.setEnabled(off);
  megaDriveNetAddress.setEnabled(off);
  megaDriveNetStop.setEnabled(!off);
  string text = netplay.statusText();
  if(!text) text = "Two computers: load the same game on both, one player presses Host, the other types the host's address and presses Join. Mega Drive and 32X cartridges; UDP port 32320";
  if(text != megaDriveNetStatus.text()) megaDriveNetStatus.setText(text);
}

//cart names, marked when the cart's file exists, and the chosen cart selected
auto OptionSettings::refreshRamCart() -> void {
  megaDriveRamCartOption.setChecked(settings.megadrive.ramCart);
  u32 type = settings.megadrive.ramCartType;
  for(auto item : megaDriveRamCartTypeOption.items()) {
    if(item.attribute("type").natural() == type) item.setSelected();
  }
  for(auto item : megaDriveRamCartSlotOption.items()) {
    u32 slot = item.attribute("slot").natural();
    item.setText({"cart ", slot, file::exists(ramCartLocation(slot, type)) ? "" : " (none)"});
    if(slot == settings.megadrive.ramCartSlot) item.setSelected();
  }
}
