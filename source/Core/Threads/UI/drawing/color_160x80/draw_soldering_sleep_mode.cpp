#include "ui_drawing.hpp"

#if defined(LCD_160x80) && !defined(COLOR_GAUGE_UI) // classic (Pinecil-style) screens
void ui_draw_soldering_detailed_sleep(TemperatureType_t tipTemp) {

  Display::clearScreen();
  Display::addColorZone(0, 0, 159, 79, UIColor::Sleep);
  Display::setCursor(0, 8);
  Display::print(translatedString(Tr->SleepingAdvancedString), FontStyle::SMALL);
  Display::setCursor(0, 32);
  Display::print(translatedString(Tr->SleepingTipAdvancedString), FontStyle::SMALL);
  Display::printNumber(tipTemp, 3, FontStyle::SMALL);
  Display::printSymbolDeg(FontStyle::SMALL);

  Display::setCursor(0, 48);
  Display::print(translatedString(Tr->InputVoltageString), FontStyle::SMALL);
  Display::setCursor(96, 48);
  printVoltage();
  Display::print(SmallSymbolVolts, FontStyle::SMALL);

  Display::refresh();
}

void ui_draw_soldering_basic_sleep(TemperatureType_t tipTemp) {

  Display::clearScreen();
  Display::addColorZone(0, 0, 159, 79, UIColor::Sleep);
  Display::setCursor(44, 0);
  Display::print(LargeSymbolSleep, FontStyle::LARGE);
  Display::setCursor(44, 40);
  Display::printNumber(tipTemp, 3, FontStyle::LARGE);
  Display::printSymbolDeg(FontStyle::EXTRAS);

  Display::refresh();
}
#endif
