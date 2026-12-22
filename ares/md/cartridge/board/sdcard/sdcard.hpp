//The SD card controllers a flash cart can have, for "deep SD card data storage" (MicroNut99/SDCard-DeepStorage: a
//game keeps its data in files on the cart's card and fetches it while it runs). A cart model picks one; more are added
//here as their probes run on the console.
//
//  "medpro"  the Mega EverDrive PRO: krikzz's MCU behind the FIFO at 0xA130D0 (edio.hpp) - its file system, the FIFO
//            reads, the bulk copy into the cart's PSRAM. The card is a folder. Proven on the console (16-21 Dec 2026).
//  "x7"      the Mega EverDrive X7 (the X series): the card's SPI lines at 0xA130E2-E7 (x7.hpp) - the game speaks SPI
//            and FAT itself. The card is an image file or a folder (made into a FAT32 volume). UNPROVEN: the
//            register map is the public notes', the X7's SD probe has not run on a console.
//  "none"    no controller: the I/O block's SD registers do not answer.
//
//Chosen by the cart model (the EverDrive PRO: medpro; the X7: x7), or by ARES_SD_CONTROLLER=<name> to try another on
//the same cart. The card: the cart's "sdcard" attribute (headless --sdcard <folder|image>; desktop Settings > Options,
//"SD card"), else ARES_SD, else (medpro only) ARES_EDIO_SD.
#include "sd-image.hpp"
#include "spi-sd.hpp"
#include "x7.hpp"

struct SdCard {
  std::string kind = "medpro";              //the controller
  std::string path;                         //the card
  X7Sd x7;

  static auto names() -> std::vector<std::string> { return {"medpro", "x7", "none"}; }

  auto choose(const std::string& cartModel, const std::string& attributePath) -> void {
    kind = cartModel == "x7" ? "x7" : "medpro";
    if(auto e = getenv("ARES_SD_CONTROLLER"); e && *e) {
      std::string k = e; bool known = false;
      for(auto& n : names()) known |= n == k;
      if(known) kind = k; else printf("[SD] ARES_SD_CONTROLLER=%s: not a controller here (medpro, x7, none)\n", e);
    }
    path = attributePath;
    if(path.empty()) if(auto e = getenv("ARES_SD")) path = e;
    if(path.empty() && kind == "medpro") if(auto e = getenv("ARES_EDIO_SD")) path = e;
  }
};
