#ifndef UI_DRAWING_UI_DRAWING_HPP_
#define UI_DRAWING_UI_DRAWING_HPP_
#include "Buttons.hpp"
#include "Display.hpp"
#include "OperatingModeUtilities.h"
#include "Settings.h"
#include "configuration.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
void ui_draw_warning_undervoltage(void);
void ui_draw_power_source_icon(void);                            // Draw a single character wide power source icon
void ui_draw_tip_temperature(bool symbol, const FontStyle font); // Draw tip temp, aware of conversions
bool warnUser(const char *warning, const ButtonState buttons);   // Print a full screen warning to the user
void ui_draw_cjc_sampling(const uint8_t num_dots);               // Draws the CJC info text and progress dots
void ui_draw_debug_menu(const uint8_t item_number);              // Draws the debug menu state
void ui_draw_homescreen_detailed(TemperatureType_t tipTemp);     // Drawing the home screen -- Detailed mode
void ui_draw_homescreen_simplified(TemperatureType_t tipTemp);   // Drawing the home screen -- Simple mode
void ui_pre_render_assets(void);                                 // If any assets need to be pre-rendered into ram
// Soldering mode
void ui_draw_soldering_power_status(bool boost_mode_on);
void ui_draw_soldering_basic_status(bool boostModeOn);
void ui_draw_soldering_detailed_sleep(TemperatureType_t tipTemp);
void ui_draw_soldering_basic_sleep(TemperatureType_t tipTemp);
void ui_draw_soldering_profile_advanced(TemperatureType_t tipTemp, TemperatureType_t profileCurrentTargetTemp, uint32_t phaseElapsedSeconds, uint32_t phase, const uint32_t phaseTimeGoal);
// Colour gauge screen (HS-02 color_160x80 only) -- supersedes the detailed/basic homescreen and
// soldering variants above plus the sleep screens, with one consistent layout for all 4 states.
void ui_draw_home_gauge_idle(TemperatureType_t tipTemp);
void ui_draw_home_gauge_soldering(bool boostModeOn);
void ui_draw_home_gauge_sleep(TemperatureType_t tipTemp);

#ifdef LCD_160x80
// Colour accents for the 160x80 panel (RGB565). Applied to mono screens via Display::addColorZone.
namespace UIColor {
constexpr uint16_t White  = 0xFFFF;
constexpr uint16_t Grey   = 0x8C71;
constexpr uint16_t Green  = 0x4FEA; // ready / at temperature / 20V
constexpr uint16_t Yellow = 0xFFE0;
constexpr uint16_t Orange = 0xFD20; // heating up
constexpr uint16_t Ember  = 0xFB00; // deep orange (boost flame)
constexpr uint16_t Red    = 0xF8A2; // warnings / overload
constexpr uint16_t Cool   = 0x5DDF; // cooling down / above set point
constexpr uint16_t Sleep  = 0x3B9F; // standby
constexpr uint16_t Amber  = 0xFDA0; // menu values
} // namespace UIColor
uint16_t ui_color_tip_state(bool boostModeOn); // heating/ready/cooling/cold, boost = flickering flame
uint16_t ui_color_hot_tip(void);               // home screen: blinking red/orange while the tip is >= 50C
uint16_t ui_color_power_load(void);            // green < 50%, yellow < 80%, red above (of available power)
uint16_t ui_color_pd_tier(void);               // 20V green, 15/12V yellow, 9V orange, none red
// Draws a small up/down arrow when the tip temperature changes quickly (>3C/s); returns true if drawn
bool ui_draw_trend_arrow(uint8_t x, uint8_t y, uint16_t rgb);
// Tip is more than 5C above the set point and still cooling down to it
bool ui_tip_is_cooling(void);
// 13x13 snowflake icon (top-left x,y) in the given colour
void ui_draw_snowflake(uint8_t x, uint8_t y, uint16_t rgb, uint8_t scale = 1); // scale: block size per design pixel
// Idle screen: tip is still hot enough to burn (>= 50C)
bool ui_tip_is_hot(void);

// Power bar + wattage readout for the 160x80 soldering screens
void ui_draw_power_bar(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1);
void ui_print_power_watts(void);
#endif

// Temp change
void ui_draw_temperature_change(void);
// USB-PD debug
void ui_draw_usb_pd_debug_state(const uint16_t vbus_sense_state, const uint8_t stateNumber);
void ui_draw_usb_pd_debug_pdo(const uint8_t entry_num, const uint16_t min_voltage, const uint16_t max_voltage, const uint16_t current_a_x100, const uint16_t wattage);
// Utils
void printVoltage(void);
#endif // UI_DRAWING_UI_DRAWING_HPP_
