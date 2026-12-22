//board/dvfx/fxm_ares.cpp - the 'dvfx' model (fxm/fxm.cpp, the game's own, unchanged) in the namespace the board includes
//its header in (board.cpp is included inside ares::MegaDrive). The system headers first, so the copy's own includes of
//them are empty inside the namespace.
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
namespace ares::MegaDrive {
#include "fxm/fxm.cpp"
}
