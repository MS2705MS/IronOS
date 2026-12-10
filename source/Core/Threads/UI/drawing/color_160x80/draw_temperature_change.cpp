#include "ui_drawing.hpp"

#ifdef LCD_160x80
void ui_draw_temperature_change(void) {
#ifdef MODEL_HS02
  // HS-02: DOWN (the key next to the tip) lowers, UP raises (TemperatureAdjust.cpp). The keys stay
  // where they are when the screen flips for left-handed use, so the symbols follow the rotation:
  // "-" is always drawn on the tip side of the screen, "+" on the other side.
  const bool reversed = !getSettingValue(SettingsOptions::ReverseButtonTempChangeEnabled) != Display::getRotation();
#else
  const bool reversed = getSettingValue(SettingsOptions::ReverseButtonTempChangeEnabled);
#endif
  Display::setCursor(2, 24);
  Display::print(reversed ? LargeSymbolMinus : LargeSymbolPlus, FontStyle::LARGE);

  Display::print(SmallSymbolSpace, FontStyle::SMALL);
  Display::printNumber(getSettingValue(SettingsOptions::SolderingTemp), 3, FontStyle::LARGE);
  Display::printSymbolDeg(FontStyle::EXTRAS);
  Display::print(SmallSymbolSpace, FontStyle::SMALL);
  Display::print(reversed ? LargeSymbolPlus : LargeSymbolMinus, FontStyle::LARGE);
}
#endif
