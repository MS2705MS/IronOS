#include "BSP.h"
#include "BSP_Power.h"
#include "configuration.h"

// Initialisation to be performed with scheduler active
void postRToSInit() {
#ifdef POW_CH224
  // Settings are loaded by now; hwInit() requested 20V as a safe default, switch to the user's tier
  ch224ApplyVoltageSetting();
#endif
}
