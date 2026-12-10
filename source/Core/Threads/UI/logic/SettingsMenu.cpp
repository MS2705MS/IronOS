#include "ui_drawing.hpp"
#include "Display.hpp"
#include "OperatingModes.h"
#include "ScrollMessage.hpp"

#define HELP_TEXT_TIMEOUT_TICKS (TICKS_SECOND * 3)
/*
 * The settings menu is the most complex bit of GUI code we have
 * The menu consists of a two tier menu
 * Main menu -> Categories
 * Secondary menu -> Settings
 *
 * For each entry in the menu
 */

/**
 * Prints two small lines (or one line for CJK) of short description for
 * setting items and prepares cursor after it.
 * @param settingsItemIndex Index of the setting item.
 * @param cursorCharPosition Custom cursor char position to set after printing
 * description.
 */
static void printShortDescription(SettingsItemIndex settingsItemIndex, uint16_t cursorCharPosition) {
  // print short description (default single line, explicit double line)
  uint8_t shortDescIndex = static_cast<uint8_t>(settingsItemIndex);
  Display::printWholeScreen(translatedString(Tr->SettingsShortNames[shortDescIndex]));

// prepare cursor for value
// make room for scroll indicator
#ifdef LCD_160x80
  Display::setCursor(4, 40);
  Display::addColorZone(0, 40, 159, 79, UIColor::Amber); // the value you change stands out
#else
  Display::setCursor(cursorCharPosition * FONT_LARGE_WIDTH - 2, 0);
#endif
}

// Render a menu, based on the position given
// This will either draw the menu item, or the help text depending on how long its been since button press
void render_menu(const menuitem *item, guiContext *cxt) {
  // If recent interaction or not help text draw the entry
  if ((xTaskGetTickCount() - lastButtonTime < HELP_TEXT_TIMEOUT_TICKS) || item->description == 0) {

    if (item->shortDescriptionSize > 0) {
      printShortDescription(item->shortDescriptionIndex, item->shortDescriptionSize);
    }
    item->draw();
  } else {

    uint16_t *isRenderingHelp = &(cxt->scratch_state.state6);
    *isRenderingHelp          = 1;
    // Draw description
    const char *description = translatedString(Tr->SettingsDescriptions[item->description - 1]);
    drawScrollingText(description, (xTaskGetTickCount() - lastButtonTime) - HELP_TEXT_TIMEOUT_TICKS);
  }
}

uint16_t getMenuLength(const menuitem *menu, const uint16_t stop) {
  // walk this menu to find the length
  uint16_t counter = 0;
  for (uint16_t pos = 0; pos < stop; pos++) {
    // End of list
    if (menu[pos].draw == nullptr) {
      return counter;
    }
    // Otherwise increment for each visible item (null == always, or if not check function)
    if (menu[pos].isVisible == nullptr || menu[pos].isVisible()) {
      counter++;
    }
  }
  return counter;
}

OperatingMode moveToNextEntry(guiContext *cxt) {
  uint16_t *mainEntry         = &(cxt->scratch_state.state1);
  uint16_t *subEntry          = &(cxt->scratch_state.state2);
  uint16_t *currentMenuLength = &(cxt->scratch_state.state5);
  uint16_t *isRenderingHelp   = &(cxt->scratch_state.state6);

  if (*isRenderingHelp) {
    *isRenderingHelp = 0;
  } else {
    *currentMenuLength = 0; // Reset menu length
    // Scroll down
    // We can increment freely _once_
    cxt->transitionMode = TransitionAnimation::Down;
    if (*subEntry == 0) {
      (*mainEntry) += 1;

      if (rootSettingsMenu[*mainEntry].draw == nullptr) {
        // We are off the end of the menu now
        saveSettings();
        cxt->transitionMode = TransitionAnimation::Left;
        return OperatingMode::HomeScreen;
      }
      // Check if visible
      if (rootSettingsMenu[*mainEntry].isVisible != nullptr && !rootSettingsMenu[*mainEntry].isVisible()) {
        // We need to move on as this one isn't visible
        return moveToNextEntry(cxt);
      }
    } else {
      (*subEntry) += 1;

      // If the new entry is null, we need to exit
      if (subSettingsMenus[*mainEntry][(*subEntry) - 1].draw == nullptr) {
        (*subEntry)         = 0; // Reset back to the main menu
        cxt->transitionMode = TransitionAnimation::Left;
        // Have to break early to avoid the below check underflowing
        return OperatingMode::SettingsMenu;
      }
      // Check if visible
      if (subSettingsMenus[*mainEntry][(*subEntry) - 1].isVisible != nullptr && !subSettingsMenus[*mainEntry][(*subEntry) - 1].isVisible()) {
        // We need to move on as this one isn't visible
        return moveToNextEntry(cxt);
      }
    }
  }
  return OperatingMode::SettingsMenu;
}

#ifdef MODEL_HS02
// Step back one visible entry (3-key HS-02 layout). Stops at the first entry instead of leaving the menu.
static void moveToPrevEntry(guiContext *cxt) {
  uint16_t *mainEntry         = &(cxt->scratch_state.state1);
  uint16_t *subEntry          = &(cxt->scratch_state.state2);
  uint16_t *currentMenuLength = &(cxt->scratch_state.state5);
  uint16_t *isRenderingHelp   = &(cxt->scratch_state.state6);

  if (*isRenderingHelp) {
    *isRenderingHelp = 0;
    return;
  }
  *currentMenuLength = 0;
  if (*subEntry == 0) {
    uint16_t pos = *mainEntry;
    while (pos > 0) {
      pos--;
      if (rootSettingsMenu[pos].isVisible == nullptr || rootSettingsMenu[pos].isVisible()) {
        *mainEntry          = pos;
        cxt->transitionMode = TransitionAnimation::Up;
        return;
      }
    }
  } else {
    const menuitem *menu = subSettingsMenus[*mainEntry];
    uint16_t        pos  = (*subEntry) - 1; // index of the current entry
    while (pos > 0) {
      pos--;
      if (menu[pos].isVisible == nullptr || menu[pos].isVisible()) {
        *subEntry           = pos + 1;
        cxt->transitionMode = TransitionAnimation::Up;
        return;
      }
    }
  }
}
#endif /* MODEL_HS02 */

OperatingMode gui_SettingsMenu(const ButtonState buttons, guiContext *cxt) {
  // Render out the current settings menu
  // State 1 -> Root menu
  // State 2 -> Sub entry
  // Draw main entry if sub-entry is 0, otherwise draw sub-entry

  uint16_t *mainEntry              = &(cxt->scratch_state.state1);
  uint16_t *subEntry               = &(cxt->scratch_state.state2);
  uint32_t *autoRepeatAcceleration = &(cxt->scratch_state.state3);
  uint32_t *autoRepeatTimer        = &(cxt->scratch_state.state4);
  uint16_t *currentMenuLength      = &(cxt->scratch_state.state5);
  uint16_t *isRenderingHelp        = &(cxt->scratch_state.state6);

  const menuitem *currentMenu;
  // Draw the currently on screen item
  uint16_t currentScreen;
  if (*subEntry == 0) {
    // Drawing main menu
    currentMenu   = rootSettingsMenu;
    currentScreen = *mainEntry;
  } else {
    // Drawing sub menu
    currentMenu   = subSettingsMenus[*mainEntry];
    currentScreen = (*subEntry) - 1;
  }
  render_menu(&(currentMenu[currentScreen]), cxt);

  // Update the cached menu length if unknown
  if (*currentMenuLength == 0) {
    // We walk the current menu to find the length
    *currentMenuLength = getMenuLength(currentMenu, 128 /* Max length of any menu*/);
  }

  if (*isRenderingHelp == 0) {
    //  Draw scroll

    // Get virtual pos by counting entries from start to _here_
    uint16_t currentVirtualPosition = getMenuLength(currentMenu, currentScreen + 1);
    if (currentVirtualPosition > 0) {
      currentVirtualPosition--;
    }

    // The height of the indicator is screen res height / total menu entries
    uint8_t indicatorHeight = DISPLAY_HEIGHT / *currentMenuLength;
    if (indicatorHeight == 0) {
      indicatorHeight = 1; // always at least 1 pixel
    }

    uint16_t position = (DISPLAY_HEIGHT * (uint16_t)currentVirtualPosition) / *currentMenuLength;

    bool showScrollbar = true;

    // Store if its the last option for this setting
    bool isLastOptionForSetting = false;
    if ((int)currentMenu[currentScreen].autoSettingOption < (int)SettingsOptions::SettingsOptionsLength) {
      isLastOptionForSetting = isLastSettingValue(currentMenu[currentScreen].autoSettingOption);
    }

    // Last settings menu entry, reset scroll show back so it flashes
    if (isLastOptionForSetting) {
      showScrollbar = false;
    }

    // Or Flash it
    showScrollbar |= (xTaskGetTickCount() % (TICKS_SECOND / 4) < (TICKS_SECOND / 8));

    if (showScrollbar) {
      Display::drawScrollIndicator((uint8_t)position, indicatorHeight);
    }
  }

  // Now handle user button input
  auto callIncrementHandler = [&]() {
    if (currentMenu[currentScreen].incrementHandler != nullptr) {
      currentMenu[currentScreen].incrementHandler();
    } else if ((int)currentMenu[currentScreen].autoSettingOption < (int)SettingsOptions::SettingsOptionsLength) {
      nextSettingValue(currentMenu[currentScreen].autoSettingOption);
    }
    return false;
  };

#ifdef MODEL_HS02
  // Three-key layout (HS-02): UP = previous entry / value +, DOWN = next entry / value -,
  // OK = enter (root) / next entry (inside a group), OK long = back (handled generically below).
  // getButtonB() is the UP key (BUTTON_B_*), getButtonA() is the DOWN key (BUTTON_F_*).
  {
    // Custom handlers own their range rules (boost/sleep temp, PD tier) or have side effects
    // (unit conversion, rotation, CJC confirmation), so DOWN must never bypass them with a raw
    // prevSettingValue(): use the explicit reverse step where one exists, else run the handler
    // (two-state toggles and actions behave the same in both directions).
    auto decrementValue = [&]() {
      const auto handler = currentMenu[currentScreen].incrementHandler;
      if (handler != nullptr) {
        if (!settingsMenuStepBack(handler)) {
          handler();
        }
      } else if ((int)currentMenu[currentScreen].autoSettingOption < (int)SettingsOptions::SettingsOptionsLength) {
        prevSettingValue(currentMenu[currentScreen].autoSettingOption);
      }
    };
    // While a value key is held, pause 2 s when the value wraps (max -> min / min -> max), like
    // the upstream long-press, so holding UP on the power limit cannot run straight into "off".
    auto pauseAtWrap = [&](uint16_t before) {
      const auto opt = currentMenu[currentScreen].autoSettingOption;
      if ((int)opt < (int)SettingsOptions::SettingsOptionsLength) {
        const uint16_t after   = getSettingValue(opt);
        const bool     wrapped = (buttons == BUTTON_B_LONG && after < before) || (buttons == BUTTON_F_LONG && after > before);
        if (wrapped) {
          (*autoRepeatTimer) += TICKS_SECOND * 2;
        }
      }
    };
    auto repeatDue = [&]() {
      if (xTaskGetTickCount() + (*autoRepeatAcceleration) > (*autoRepeatTimer) + PRESS_ACCEL_INTERVAL_MAX) {
        (*autoRepeatTimer) = xTaskGetTickCount();
        (*autoRepeatAcceleration) += PRESS_ACCEL_STEP;
        if ((PRESS_ACCEL_INTERVAL_MAX - (*autoRepeatAcceleration)) < PRESS_ACCEL_INTERVAL_MIN) {
          (*autoRepeatAcceleration) = PRESS_ACCEL_INTERVAL_MAX - PRESS_ACCEL_INTERVAL_MIN;
        }
        return true;
      }
      return false;
    };
    const bool inGroup = (*subEntry != 0);
    switch (buttons) {
    case BUTTON_OK_SHORT:
      if (*isRenderingHelp) {
        *isRenderingHelp = 0;
        return OperatingMode::SettingsMenu;
      }
      if (inGroup) {
        return moveToNextEntry(cxt);
      }
      *currentMenuLength = 0;
      if (currentMenu[currentScreen].incrementHandler != nullptr) {
        currentMenu[currentScreen].incrementHandler(); // root action item
      } else {
        (*subEntry) += 1;
        cxt->transitionMode = TransitionAnimation::Right;
      }
      return OperatingMode::SettingsMenu;
    case BUTTON_B_SHORT: // UP
    case BUTTON_B_LONG:
      if (buttons == BUTTON_B_LONG && !repeatDue()) {
        return OperatingMode::SettingsMenu;
      }
      if (*isRenderingHelp) {
        *isRenderingHelp = 0;
        return OperatingMode::SettingsMenu;
      }
      if (inGroup) {
        *currentMenuLength = 0;
        const auto opt    = currentMenu[currentScreen].autoSettingOption;
        const uint16_t before = ((int)opt < (int)SettingsOptions::SettingsOptionsLength) ? getSettingValue(opt) : 0;
        callIncrementHandler();
        pauseAtWrap(before);
      } else {
        moveToPrevEntry(cxt);
      }
      return OperatingMode::SettingsMenu;
    case BUTTON_F_SHORT: // DOWN
    case BUTTON_F_LONG:
      if (buttons == BUTTON_F_LONG && !repeatDue()) {
        return OperatingMode::SettingsMenu;
      }
      if (*isRenderingHelp) {
        *isRenderingHelp = 0;
        return OperatingMode::SettingsMenu;
      }
      if (inGroup) {
        *currentMenuLength = 0;
        const auto opt    = currentMenu[currentScreen].autoSettingOption;
        const uint16_t before = ((int)opt < (int)SettingsOptions::SettingsOptionsLength) ? getSettingValue(opt) : 0;
        decrementValue();
        pauseAtWrap(before);
        return OperatingMode::SettingsMenu;
      }
      return moveToNextEntry(cxt);
    default:
      break; // NONE, OK long (back), both-keys: generic handling below
    }
  }
#endif /* MODEL_HS02 */

  // Modify a button value before processing a key press if setting to swap buttons is enabled
  bool    swapButtonSettings = getSettingValue(SettingsOptions::ReverseButtonSettings);
  uint8_t buttonPress;
  switch (buttons) {
  case BUTTON_F_LONG:
    buttonPress = swapButtonSettings ? BUTTON_B_LONG : BUTTON_F_LONG;
    break;
  case BUTTON_F_SHORT:
    buttonPress = swapButtonSettings ? BUTTON_B_SHORT : BUTTON_F_SHORT;
    break;
  case BUTTON_B_LONG:
    buttonPress = swapButtonSettings ? BUTTON_F_LONG : BUTTON_B_LONG;
    break;
  case BUTTON_B_SHORT:
    buttonPress = swapButtonSettings ? BUTTON_F_SHORT : BUTTON_B_SHORT;
    break;
  case BUTTON_OK_SHORT:
    buttonPress = BUTTON_F_SHORT; // Dedicated OK button selects/enters, ignoring button swap
    break;
  case BUTTON_OK_LONG:
    buttonPress = BUTTON_BOTH; // OK long-press goes back one level (submenu -> root -> home)
    break;
  default:
    buttonPress = buttons;
    break;
  }

  OperatingMode newMode = OperatingMode::SettingsMenu;
  switch (buttonPress) {
  case BUTTON_NONE:
    (*autoRepeatAcceleration) = 0; // reset acceleration
    (*autoRepeatTimer)        = 0; // reset acceleration
    break;
  case BUTTON_BOTH:
    if (*subEntry == 0) {
      saveSettings();
      cxt->transitionMode = TransitionAnimation::Left;
      return OperatingMode::HomeScreen;
    } else {
      cxt->transitionMode = TransitionAnimation::Left;
      *subEntry           = 0;
      return OperatingMode::SettingsMenu;
    }
    break;
  case BUTTON_F_LONG:
    if (xTaskGetTickCount() + (*autoRepeatAcceleration) > (*autoRepeatTimer) + PRESS_ACCEL_INTERVAL_MAX) {
      callIncrementHandler();
      // Update the check for if its the last version
      bool isLastOptionForSetting = false;
      if ((int)currentMenu[currentScreen].autoSettingOption < (int)SettingsOptions::SettingsOptionsLength) {
        isLastOptionForSetting = isLastSettingValue(currentMenu[currentScreen].autoSettingOption);
      }

      if (isLastOptionForSetting) {
        (*autoRepeatTimer) = TICKS_SECOND * 2;
      } else {
        (*autoRepeatTimer) = 0;
      }
      (*autoRepeatTimer) += xTaskGetTickCount();
      (*autoRepeatAcceleration) += PRESS_ACCEL_STEP;
      *currentMenuLength = 0; // Reset incase menu visible changes
    }
    break;
  case BUTTON_F_SHORT:
    // Increment setting
    if (*isRenderingHelp) {
      *isRenderingHelp = 0;
    } else {
      *currentMenuLength = 0; // Reset incase menu visible changes
      if (*subEntry == 0) {
        // In a root menu, if its null handler we enter the menu
        if (currentMenu[currentScreen].incrementHandler != nullptr) {
          currentMenu[currentScreen].incrementHandler();
        } else {
          (*subEntry) += 1;
          cxt->transitionMode = TransitionAnimation::Right;
        }
      } else {
        callIncrementHandler();
      }
    }
    break;
  case BUTTON_B_LONG:
    if (xTaskGetTickCount() + (*autoRepeatAcceleration) > (*autoRepeatTimer) + PRESS_ACCEL_INTERVAL_MAX) {
      (*autoRepeatTimer) = xTaskGetTickCount();
      (*autoRepeatAcceleration) += PRESS_ACCEL_STEP;
    } else {
      break;
    }
    /* Fall through*/
  case BUTTON_B_SHORT:
    // Increment menu item
    newMode = moveToNextEntry(cxt);
    break;
  default:
    break;
  }

  if ((PRESS_ACCEL_INTERVAL_MAX - (*autoRepeatAcceleration)) < PRESS_ACCEL_INTERVAL_MIN) {
    (*autoRepeatAcceleration) = PRESS_ACCEL_INTERVAL_MAX - PRESS_ACCEL_INTERVAL_MIN;
  }

  // Otherwise we stay put for next render iteration
  return newMode;
}
