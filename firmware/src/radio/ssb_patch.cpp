// El parche de SSB es de Vadim Afonkin y no es parte de HamOS 25: se toma de la librería PU2CLR SI4735 al compilar.
#include <Arduino.h>
#include "ssb_patch.h"
#if __has_include(<patch_init.h>)
#include <patch_init.h>
const uint8_t* ssbPatchData(int& n) { n = sizeof ssb_patch_content; return ssb_patch_content; }
#else
const uint8_t* ssbPatchData(int& n) { n = 0; return nullptr; }
#endif
