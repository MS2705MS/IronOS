#include "ui_drawing.hpp"
#include <OperatingModes.h>
#if defined(LCD_160x80) && !defined(COLOR_GAUGE_UI) // classic (Pinecil-style) screens

extern uint8_t buttonAF[sizeof(buttonA)];
extern uint8_t buttonBF[sizeof(buttonB)];
extern uint8_t disconnectedTipF[sizeof(disconnectedTip)];

void ui_draw_homescreen_detailed(TemperatureType_t tipTemp) {
  // Print power source
  Display::setCursor(132, 0);
  Display::print(PowerSourceNames[getPowerSourceNumber()], FontStyle::SMALL, 2);
  // Print voltage
  Display::setCursor(96, 16);
  printVoltage();
  Display::print(SmallSymbolVolts, FontStyle::SMALL);
  const uint16_t pdColour = ui_color_pd_tier();
  Display::addColorZone(132, 0, 159, 15, pdColour); // supply name
  Display::addColorZone(96, 16, 159, 31, pdColour); // input voltage
  if (isTipDisconnected()) {
    // Draw in missing tip symbol
    Display::drawArea(52, 32, 56, 32, disconnectedTip);
    Display::addColorZone(52, 32, 107, 63, UIColor::Red);
  } else {
    // Print tip temp. While the tip is still hot (cooling down) it blinks blue and a large
    // snowflake sits below the input voltage.
    const bool cooling  = ui_tip_is_hot();
    const bool blinkOff = (xTaskGetTickCount() % 1000 < 300) && (cooling || (getSettingValue(SettingsOptions::CoolingTempBlink) && (tipTemp > 55)));
    Display::setCursor(4, 24);
    if (!blinkOff) {
      // OFF 300ms ON 700ms
      ui_draw_tip_temperature(true, FontStyle::LARGE); // draw in the temp
      Display::addColorZone(4, 24, 95, 55, cooling ? UIColor::Cool : UIColor::White);
    }
    if (HS02_UI_SNOWFLAKE && cooling) {
      ui_draw_snowflake(115, 34, UIColor::Cool, 2); // 26x26 in the free area x 96..159, y 32..63
    }
    if (HS02_UI_HOT_WARNING && ui_tip_is_hot()) {
      // Burn hazard hint on the free bottom row
      Display::setCursor(2, 64); // text rows must be 8-aligned
      Display::print(translatedString(Tr->WarningHotTip), FontStyle::SMALL);
      Display::addColorZone(0, 64, 159, 79, ui_color_hot_tip());
    }
    // Print set temp
    Display::setCursor(40, 0);
    Display::printNumber(getSettingValue(SettingsOptions::SolderingTemp), 3, FontStyle::SMALL);
    Display::printSymbolDeg(FontStyle::EXTRAS);
  }
}
#endif
