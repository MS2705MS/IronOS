#include "ui_drawing.hpp"

#ifdef LCD_160x80
void ui_draw_temperature_change(void) {
#ifdef MODEL_HS02
  // UP raises the temperature on the HS-02 (TemperatureAdjust.cpp), so the symbols swap sides too
  const bool reversed = !getSettingValue(SettingsOptions::ReverseButtonTempChangeEnabled);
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
