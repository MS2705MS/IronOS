#include "BSP_Power.h"
#include "TipThermoModel.h"
#include "main.hpp"
#include "power.hpp"
#include "ui_drawing.hpp"
#ifdef LCD_160x80

int32_t getX10WattageLimits(); // PIDThread.cpp

// Tip temperature in C regardless of the display unit
static TemperatureType_t tipC() { return TipThermoModel::getTipInC(); }

uint16_t ui_color_tip_state(bool boostModeOn) {
  if (boostModeOn) {
    // Flame flicker: pseudo-random orange/ember/yellow, a new shade every ~80ms
    uint32_t h = (xTaskGetTickCount() / (TICKS_100MS * 8 / 10)) * 2654435761u;
    switch ((h >> 29) % 3) {
    case 0:
      return UIColor::Yellow;
    case 1:
      return UIColor::Orange;
    default:
      return UIColor::Ember;
    }
  }
  const TemperatureType_t t = tipC();
  if (t < 50) {
    return UIColor::Grey;
  }
  const TemperatureType_t target = currentTempTargetDegC;
  if (target <= 0) {
    return UIColor::White;
  }
  const TemperatureType_t d = t - target;
  if (d < -5) {
    return UIColor::Orange;
  }
  if (d > 5) {
    return UIColor::White; // cooling down: no colour change, a snowflake is shown instead
  }
  return UIColor::Green;
}

bool ui_tip_is_cooling(void) {
  const TemperatureType_t target = currentTempTargetDegC;
  return target > 0 && tipC() > target + 5;
}

bool ui_tip_is_hot(void) { return tipC() >= 50; }

static void snowPixel(uint8_t x, uint8_t y, uint8_t px, uint8_t py, uint8_t scale) {
  const uint8_t x0 = x + px * scale;
  const uint8_t y0 = y + py * scale;
  Display::drawFilledRect(x0, y0, x0 + scale - 1, y0 + scale - 1, false);
}

void ui_draw_snowflake(uint8_t x, uint8_t y, uint16_t rgb, uint8_t scale) {
  // 13x13 design, every design pixel drawn as a scale x scale block.
  // Eight arms through the centre (6,6) plus little forks on the four main arms
  for (uint8_t i = 0; i <= 12; i++) {
    snowPixel(x, y, 6, i, scale); // vertical
    snowPixel(x, y, i, 6, scale); // horizontal
    if (i >= 2 && i <= 10) {
      snowPixel(x, y, i, i, scale);      // diagonal
      snowPixel(x, y, 12 - i, i, scale); // anti-diagonal
    }
  }
  const uint8_t forks[][2] = {{5, 1}, {7, 1}, {5, 11}, {7, 11}, {1, 5}, {1, 7}, {11, 5}, {11, 7}};
  for (const auto &f : forks) {
    snowPixel(x, y, f[0], f[1], scale);
  }
  Display::addColorZone(x, y, x + 13 * scale - 1, y + 13 * scale - 1, rgb);
}

uint16_t ui_color_hot_tip(void) {
  if (tipC() < 50) {
    return UIColor::White;
  }
  return ((xTaskGetTickCount() / (TICKS_SECOND / 2)) & 1) ? UIColor::Red : UIColor::Orange;
}

uint16_t ui_color_power_load(void) {
  int32_t maxX10 = getX10WattageLimits();
  if (maxX10 <= 0) {
    return UIColor::Red;
  }
  const uint32_t pct = (x10WattHistory.average() * 100) / (uint32_t)maxX10;
  if (pct < 50) {
    return UIColor::Green;
  }
  if (pct < 80) {
    return UIColor::Yellow;
  }
  return UIColor::Red;
}

uint16_t ui_color_pd_tier(void) {
#ifdef POW_CH224
  switch (ch224ActiveVoltage()) {
  case 20:
    return UIColor::Green;
  case 15:
  case 12:
    return UIColor::Yellow;
  case 9:
    return UIColor::Orange;
  default:
    return ch224IsProbing() ? UIColor::Grey : UIColor::Red;
  }
#else
  return UIColor::White;
#endif
}

bool ui_draw_trend_arrow(uint8_t x, uint8_t y, uint16_t rgb) {
  // Sample the tip temperature every 250ms; compare with the sample from ~1s ago
  static TemperatureType_t samples[4] = {0, 0, 0, 0};
  static uint8_t           slot       = 0;
  static TickType_t        lastSample = 0;
  const TickType_t         now        = xTaskGetTickCount();
  if ((now - lastSample) >= (TICKS_SECOND / 4)) {
    lastSample    = now;
    slot          = (slot + 1) & 3;
    samples[slot] = tipC();
  }
  const TemperatureType_t rate = samples[slot] - samples[(slot + 1) & 3]; // C per ~0.75-1s
  int8_t                  dir  = 0;
  if (rate > 3) {
    dir = 1;
  } else if (rate < -3) {
    dir = -1;
  }
  if (dir == 0) {
    return false;
  }
  // 11px wide, 6px tall triangle
  for (uint8_t row = 0; row < 6; row++) {
    const uint8_t half = (dir > 0) ? row : (5 - row);
    Display::drawFilledRect(x + 5 - half, y + row, x + 5 + half, y + row, false);
  }
  Display::addColorZone(x, y, x + 10, y + 5, rgb);
  return true;
}

#endif
