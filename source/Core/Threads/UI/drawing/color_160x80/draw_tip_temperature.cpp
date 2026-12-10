#include "OperatingModeUtilities.h"
#include "OperatingModes.h"
#include "SolderingCommon.h"
#include "TipThermoModel.h"
#ifdef LCD_160x80

void ui_draw_tip_temperature(bool symbol, const FontStyle font) {
  // Draw tip temp handling unit conversion & tolerance near setpoint
  TemperatureType_t Temp = getTipTemp();

#ifdef MODEL_HS02
  // Below ~50C the HS-02B thermocouple cannot resolve the tip temperature (it sits on a fixed
  // 20C ambient estimate, see ThermoModel.cpp), so show the honest bound instead: "<50".
  const bool              inF           = getSettingValue(SettingsOptions::TemperatureInF);
  const TemperatureType_t estimateBelow = inF ? 122 : 50;
  if (Temp < estimateBelow) {
    if (inF) {
      // "<122" would be 4 large glyphs and run into the voltage / trend arrow: small "<" keeps
      // the footprint within the usual 3-digit width + 12 px
      Display::print(SmallSymbolLessThan, FontStyle::SMALL);
    } else {
      Display::print(font == FontStyle::SMALL ? SmallSymbolLessThan : LargeSymbolLessThan, font);
    }
    Display::printNumber(estimateBelow, inF ? 3 : 2, font); // "<50" keeps the 3-digit width in C
  } else {
    Display::printNumber(Temp, 3, font); // Draw the tip temp out
  }
#else
  Display::printNumber(Temp, 3, font); // Draw the tip temp out
#endif
  if (symbol) {
    // For big font, can draw nice symbols, otherwise fall back to chars
    Display::printSymbolDeg(font == FontStyle::LARGE ? FontStyle::EXTRAS : font);
  }
}
#endif
