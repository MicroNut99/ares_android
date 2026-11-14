// sx_scsi_model.cpp - Sapphire docs/66: scsi_model.c in namespace sapx (beside Dracula X's 'dracx' and Gate of Thunder's 'gotx' machines,
// whose files have the same names)
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SAPM_CXX_NS
namespace ares::MegaDrive::sapx {
#include "scsi_model.c"
}
