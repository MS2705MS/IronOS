#include "power.hpp"
#include "ui_drawing.hpp"
#ifdef LCD_160x80

void ui_draw_soldering_basic_status(bool boostModeOn) {
  // Draw heating/cooling symbols
  Display::setCursor(4, 4);
  // We draw boost arrow if boosting
  Display::setCursor(16, 32);
  if (boostModeOn) {
    Display::drawSymbol(2);
  } else {
    Display::drawHeatSymbol(X10WattsToPWM(x10WattHistory.average()));
  }
  // Draw current tip temp
  Display::setCursor(44, 24);
  ui_draw_tip_temperature(true, FontStyle::LARGE);

  Display::setCursor(138, 8); // text rows are 8-aligned (15 was drawn at 8 anyway)
  ui_draw_power_source_icon();

  // Bottom row: bar of the power drawn now, with the value next to it
  ui_draw_power_bar(2, 58, 94, 69); // vertically centred on the watts text (y 56..71)
  Display::setCursor(98, 56);
  ui_print_power_watts();

  // Colour accents
  const uint16_t tempColour = ui_color_tip_state(boostModeOn);
  Display::addColorZone(16, 32, 40, 55, boostModeOn ? UIColor::Yellow : tempColour); // heat / boost symbol
  Display::addColorZone(44, 24, 137, 55, tempColour);                                 // tip temperature
  Display::addColorZone(138, 8, 159, 23, ui_color_pd_tier());                        // supply icon
  Display::addColorZone(2, 58, 94, 69, ui_color_power_load());                        // power bar
  if (HS02_UI_SNOWFLAKE && !boostModeOn && ui_tip_is_cooling()) {
    ui_draw_snowflake(143, 36, UIColor::Cool); // cooling down to the set point
  } else {
    ui_draw_trend_arrow(144, 38, tempColour);
  }
}

#endif
