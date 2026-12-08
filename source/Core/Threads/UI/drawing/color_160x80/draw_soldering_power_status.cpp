#include "power.hpp"
#include "ui_drawing.hpp"
#include <OperatingModes.h>
#ifdef LCD_160x80

void ui_draw_soldering_power_status(bool boost_mode_on) {
  // Print tip temp
  Display::setCursor(4, 24);
  ui_draw_tip_temperature(true, FontStyle::LARGE);

  Display::setCursor(24, 0);
  if (boost_mode_on) { // Boost mode is on
    Display::drawSymbol(2);
    // } else {
    //   Display::print(LargeSymbolSpace, FontStyle::SMALL);
  }
#ifndef NO_SLEEP_MODE
  if (getSettingValue(SettingsOptions::Sensitivity) && getSettingValue(SettingsOptions::SleepTime)) {
    Display::setCursor(120, 48);
    printCountdownUntilSleep(getSleepTimeout());
  }
#endif
  // Print power source
  Display::setCursor(132, 0);
  Display::print(PowerSourceNames[getPowerSourceNumber()], FontStyle::SMALL, 2);
  // Print set temp
  Display::setCursor(40, 0);
  Display::printNumber(getSettingValue(SettingsOptions::SolderingTemp), 3, FontStyle::SMALL);
  Display::printSymbolDeg(FontStyle::EXTRAS);
  // Print voltage
  Display::setCursor(96, 16);
  printVoltage();
  Display::print(SmallSymbolVolts, FontStyle::SMALL);
  // Print wattage
  Display::setCursor(96, 32);
  uint32_t x10Watt = x10WattHistory.average();
  {
    if (x10Watt > 999) {
      // If we exceed 99.9W we drop the decimal place to keep it all fitting
      Display::print(SmallSymbolSpace, FontStyle::SMALL);
      Display::printNumber(x10WattHistory.average() / 10, 3, FontStyle::SMALL);
    } else {
      Display::printNumber(x10WattHistory.average() / 10, 2, FontStyle::SMALL);
      Display::print(SmallSymbolDot, FontStyle::SMALL);
      Display::printNumber(x10WattHistory.average() % 10, 1, FontStyle::SMALL);
    }
    Display::print(SmallSymbolWatts, FontStyle::SMALL);
  }
  // Bottom row: bar of the power drawn now (value is printed above)
  ui_draw_power_bar(2, 66, 115, 77);

  // Colour accents
  const uint16_t loadColour = ui_color_power_load();
  const uint16_t pdColour   = ui_color_pd_tier();
  Display::addColorZone(4, 24, 95, 55, ui_color_tip_state(boost_mode_on)); // tip temperature
  if (boost_mode_on) {
    Display::addColorZone(24, 0, 39, 15, UIColor::Yellow); // boost symbol
  }
  Display::addColorZone(132, 0, 159, 15, pdColour);  // supply name
  Display::addColorZone(96, 16, 159, 31, pdColour);  // input voltage
  Display::addColorZone(96, 32, 159, 47, loadColour); // watts
  Display::addColorZone(2, 66, 115, 77, loadColour);  // power bar
  if (HS02_UI_SNOWFLAKE && !boost_mode_on && ui_tip_is_cooling()) {
    ui_draw_snowflake(98, 49, UIColor::Cool); // cooling down to the set point
  }
}
#endif
