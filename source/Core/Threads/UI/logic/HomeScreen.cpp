
#include "Buttons.hpp"
#include "OperatingModes.h"
#include "ui_drawing.hpp"

bool showExitMenuTransition = false;

OperatingMode handleHomeButtons(const ButtonState buttons, guiContext *cxt) {
  if (buttons != BUTTON_NONE && cxt->scratch_state.state1 == 0) {
    return OperatingMode::HomeScreen; // Ignore button press
  } else {
    cxt->scratch_state.state1 = 1;
  }
#ifdef MODEL_HS02
  // HS-02 three-key home screen. The key nearest the tip is DOWN (PB5, BUTTON_F_*); it heats, and
  // holding it heats straight into boost (Soldering sees the same held key as BUTTON_F_LONG).
  // Only OK opens the settings menu. The other side key (UP, BUTTON_B_*) opens temperature adjust.
  // OK long opens the debug readout.
  ButtonState key = buttons;
  switch (buttons) {
  case BUTTON_F_SHORT:
  case BUTTON_F_LONG:
    key = BUTTON_F_SHORT; // heat (boost if still held)
    break;
  case BUTTON_OK_SHORT:
    key = BUTTON_B_SHORT; // settings menu
    break;
  case BUTTON_B_SHORT:
  case BUTTON_B_LONG:
    key = BUTTON_F_LONG; // temperature adjust
    break;
  case BUTTON_OK_LONG:
    key = BUTTON_B_LONG; // debug menu
    break;
  default:
    break;
  }
  switch (key) {
#else
  switch (buttons) {
#endif
  case BUTTON_NONE:
    // Do nothing
    break;
  case BUTTON_BOTH:
    break;

  case BUTTON_B_LONG:
#if defined(COLOR_GAUGE_UI)
    // The colour gauge screen and the mono menu system share LCD buffer storage (see LCD.hpp).
    // Their slide transition routines interpret frames differently, so every crossing between
    // the two representations uses a hard cut.
    cxt->transitionMode = TransitionAnimation::None;
#else
    cxt->transitionMode = TransitionAnimation::Down;
#endif
    return OperatingMode::DebugMenuReadout;
    break;
  case BUTTON_F_LONG:
#ifdef PROFILE_SUPPORT
    if (!isTipDisconnected()) {
#if defined(COLOR_GAUGE_UI)
      cxt->transitionMode = TransitionAnimation::None;
#else
      cxt->transitionMode = TransitionAnimation::Left;
#endif
      return OperatingMode::SolderingProfile;
    } else {
      return OperatingMode::HomeScreen;
    }
#else
#if defined(COLOR_GAUGE_UI)
    cxt->transitionMode = TransitionAnimation::None;
#else
    cxt->transitionMode = TransitionAnimation::Left;
#endif
    return OperatingMode::TemperatureAdjust;
#endif
    break;
#ifndef MODEL_HS02
  case BUTTON_OK_SHORT: // Dedicated OK button enters soldering (same as front-press)
#endif
  case BUTTON_F_SHORT:
    if (!isTipDisconnected()) {
#if defined(COLOR_GAUGE_UI)
      cxt->transitionMode = TransitionAnimation::None; // Staying within the colour gauge screen family.
#else
      bool detailedView   = getSettingValue(SettingsOptions::DetailedIDLE) && getSettingValue(SettingsOptions::DetailedSoldering);
      cxt->transitionMode = detailedView ? TransitionAnimation::None : TransitionAnimation::Left;
#endif
      return OperatingMode::Soldering;
    }
    break;
  case BUTTON_B_SHORT:
#if defined(COLOR_GAUGE_UI)
    cxt->transitionMode = TransitionAnimation::None;
#else
    cxt->transitionMode = TransitionAnimation::Right;
#endif
    return OperatingMode::SettingsMenu;
    break;
  default:
    break;
  }
  return OperatingMode::HomeScreen;
}

OperatingMode drawHomeScreen(const ButtonState buttons, guiContext *cxt) {

  currentTempTargetDegC = 0; // ensure tip is off
  getInputVoltageX10(getSettingValue(SettingsOptions::VoltageDiv), 0);
  uint32_t tipTemp = TipThermoModel::getTipInC();

#if defined(COLOR_GAUGE_UI)
  ui_draw_home_gauge_idle(tipTemp);
#else
  // Setup LCD Cursor location
  if (Display::getRotation()) {
    Display::setCursor(50, 0);
  } else {
    Display::setCursor(-1, 0);
  }
  if (getSettingValue(SettingsOptions::DetailedIDLE)) {
    ui_draw_homescreen_detailed(tipTemp);
  } else {
    ui_draw_homescreen_simplified(tipTemp);
  }
#endif
  return handleHomeButtons(buttons, cxt);
}
