#include "power.hpp"
#include "ui_drawing.hpp"
#ifdef LCD_160x80

int32_t getX10WattageLimits(); // PIDThread.cpp: currently available power (x10 W) after all limits

// Horizontal bar of the power currently drawn by the tip, scaled to the power available right now
// (supply / PD tier cap, user power limit, hardware limit). Outline 1px, 1px gap, then the fill.
void ui_draw_power_bar(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
  int32_t maxX10 = getX10WattageLimits();
  if (maxX10 <= 0) {
    maxX10 = 1;
  }
  uint32_t nowX10 = x10WattHistory.average();
  Display::drawFilledRect(x0, y0, x1, y1, false);
  Display::drawFilledRect(x0 + 1, y0 + 1, x1 - 1, y1 - 1, true);
  const uint32_t inner = (uint32_t)(x1 - x0 - 3); // fill spans x0+2 .. x1-2
  uint32_t       fill  = (nowX10 * inner) / (uint32_t)maxX10;
  if (fill > inner) {
    fill = inner;
  }
  if (fill > 0) {
    Display::drawFilledRect(x0 + 2, y0 + 2, x0 + 1 + fill, y1 - 2, false);
  }
}

// Prints the drawn power as "12.3W" (or " 123W" above 99.9W), small font
void ui_print_power_watts(void) {
  uint32_t x10Watt = x10WattHistory.average();
  if (x10Watt > 999) {
    Display::print(SmallSymbolSpace, FontStyle::SMALL);
    Display::printNumber(x10Watt / 10, 3, FontStyle::SMALL);
  } else {
    Display::printNumber(x10Watt / 10, 2, FontStyle::SMALL);
    Display::print(SmallSymbolDot, FontStyle::SMALL);
    Display::printNumber(x10Watt % 10, 1, FontStyle::SMALL);
  }
  Display::print(SmallSymbolWatts, FontStyle::SMALL);
}

#endif
