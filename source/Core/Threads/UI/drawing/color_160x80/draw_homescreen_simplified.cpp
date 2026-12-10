#include "ui_drawing.hpp"

#if defined(LCD_160x80) && !defined(COLOR_GAUGE_UI) // classic (Pinecil-style) screens

extern uint8_t buttonAF[sizeof(buttonA)];
extern uint8_t buttonBF[sizeof(buttonB)];
extern uint8_t disconnectedTipF[sizeof(disconnectedTip)];

void ui_draw_homescreen_simplified(TemperatureType_t tipTemp) {
  bool tempOnDisplay          = false;
  bool tipDisconnectedDisplay = false;
  Display::drawArea(24, 8, 56, 32, buttonA);
  Display::drawArea(80, 8, 56, 32, buttonB);
  Display::setCursor(138, 8); // text rows are 8-aligned (15 was drawn at 8 anyway)
  ui_draw_power_source_icon();
  Display::addColorZone(138, 8, 159, 23, ui_color_pd_tier());
  tipDisconnectedDisplay = false;
  if (tipTemp > 55) {
    tempOnDisplay = true;
  } else if (tipTemp < 45) {
    tempOnDisplay = false;
  }
  if (isTipDisconnected()) {
    tempOnDisplay          = false;
    tipDisconnectedDisplay = true;
  }
  if (tempOnDisplay || tipDisconnectedDisplay) {
    // If we have a tip connected draw the temp, if not we leave it blank
    if (!tipDisconnectedDisplay) {
      // While hot, the bottom row alternates between the temperature and a burn-hazard hint
      if (HS02_UI_HOT_WARNING && ui_tip_is_hot() && ((xTaskGetTickCount() / (TICKS_SECOND * 3 / 2)) & 1)) {
        Display::setCursor(2, 56);
        Display::print(translatedString(Tr->WarningHotTip), FontStyle::SMALL);
        Display::addColorZone(0, 56, 159, 71, ui_color_hot_tip());
      } else if (!((ui_tip_is_hot() || getSettingValue(SettingsOptions::CoolingTempBlink)) && (xTaskGetTickCount() % 1000 < 300))) {
        Display::setCursor(42, 48);
        ui_draw_tip_temperature(true, FontStyle::LARGE); // draw in the temp
        Display::addColorZone(42, 48, 150, 79, ui_tip_is_hot() ? UIColor::Cool : UIColor::White); // cooling: blinks blue
      }
    } else {
      // Draw in missing tip symbol
      Display::drawArea(52, 48, 56, 32, disconnectedTip);
      Display::addColorZone(52, 48, 107, 79, UIColor::Red);
    }
  }
}

#endif
