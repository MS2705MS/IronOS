#include "BSP.h"
#include "BSP_Power.h"
#include "Pins.h"
#include "Settings.h"
#include "configuration.h"
#include "n32l40x.h"
#include "cmsis_os.h"

#ifdef POW_CH224
/*
 * CH224K level-config mode (CFG1 tied low on the HS-02 PCB), from the CH224K datasheet:
 *   CFG2 CFG3 -> request
 *     0    0  ->  9V
 *     0    1  -> 12V
 *     1    1  -> 15V
 *     1    0  -> 20V   (what the port previously hard-coded in hwInit)
 * The CH224K gives the MCU no negotiation feedback; the actual VBUS is measured by the ADC anyway,
 * and all heater power maths (X10WattsToPWM) use that measured voltage, so a lower tier just means
 * less available power.
 */
uint8_t ch224SnapVoltage(uint16_t volts) {
  if (volts == CH224_AUTO) {
    return CH224_AUTO;
  }
  if (volts >= 20) {
    return 20;
  }
  if (volts >= 15) {
    return 15;
  }
  if (volts >= 12) {
    return 12;
  }
  return 9;
}

extern int32_t powerSupplyWattageLimit; // PIDThread.cpp; 0 = no supply limit

static volatile uint8_t    ch224Active    = 0; // tier currently in use, 0 = none (probing / no PD)
static volatile uint8_t    ch224ProbeTier = 0; // auto mode: tier being probed, 0 = not probing
static volatile TickType_t ch224ProbeStart = 0;

static const TickType_t CH224_SETTLE_TICKS = (TICKS_100MS * 8); // renegotiation + ADC filter settle

static void ch224SetPins(uint8_t volts) {
  const bool cfg2 = (volts == 15) || (volts == 20);
  const bool cfg3 = (volts == 12) || (volts == 15);
  if (cfg2) {
    GPIO_SetBits(CH224_CFG_Port, CH224_CFG2_Pin);
  } else {
    GPIO_ResetBits(CH224_CFG_Port, CH224_CFG2_Pin);
  }
  if (cfg3) {
    GPIO_SetBits(CH224_CFG_Port, CH224_CFG3_Pin);
  } else {
    GPIO_ResetBits(CH224_CFG_Port, CH224_CFG3_Pin);
  }
}

// Supply power cap per tier. The CH224K gives no PDO information, so assume the common 3A
// limit on every tier and keep 2W headroom: 9V 25W, 12V 34W, 15V 43W, 20V 58W. A 20V/5A supply
// is still capped at 58W unless the user's own power limit is lower (the hardware cap is 65W).
// With no tier (probing, or no PD at all e.g. a 5V PC port) allow effectively nothing.
static void ch224SetActive(uint8_t volts) {
  ch224Active = volts;
  switch (volts) {
  case 9:
    powerSupplyWattageLimit = 25;
    break;
  case 12:
    powerSupplyWattageLimit = 34;
    break;
  case 15:
    powerSupplyWattageLimit = 43;
    break;
  case 20:
    powerSupplyWattageLimit = 58;
    break;
  default:
    powerSupplyWattageLimit = 1;
    break;
  }
}

// All CH224 state lives in the POW thread. The GUI (settings menu, boot) only raises this flag,
// so a menu change can never race a probe step that is running at the same time.
static volatile uint8_t ch224ReapplyPending = 0;
static TickType_t       ch224RetryAt        = 0; // no PD found: when to probe again (0 = never)

static const TickType_t CH224_RETRY_TICKS = (TICKS_SECOND * 5);

static void ch224StartProbe(uint8_t tier) {
  ch224ProbeStart = xTaskGetTickCount(); // time first, then the tier the step function looks at
  ch224ProbeTier  = tier;
  ch224SetPins(tier);
}

void ch224ApplyVoltageSetting() { ch224ReapplyPending = 1; }

uint8_t ch224ActiveVoltage() { return ch224Active; }
uint8_t ch224IsProbing() { return (ch224ProbeTier != 0 || ch224ReapplyPending) ? 1 : 0; }

// Both Auto and a fixed setting are verified on VBUS before the tier's power cap is used:
// request the tier, wait for renegotiation + the Vin filter, and accept it when the measured
// VBUS is >= 90% of nominal. Otherwise step down (20 -> 15 -> 12 -> 9V); a fixed setting starts
// at its own tier, Auto at 20V. Heating is capped to 1W while probing. If nothing is found (no
// PD source, or one that negotiates late) retry every 5s. Called every ~50ms from power_check().
static void ch224ProbeStep() {
  if (ch224ReapplyPending) {
    ch224ReapplyPending = 0;
    const uint8_t setting = ch224SnapVoltage(getSettingValue(SettingsOptions::QCIdealVoltage));
    ch224SetActive(0);
    ch224RetryAt = 0;
    ch224StartProbe(setting == CH224_AUTO ? 20 : setting);
    return;
  }
  if (ch224RetryAt != 0 && ch224ProbeTier == 0) {
    if ((int32_t)(xTaskGetTickCount() - ch224RetryAt) >= 0) {
      ch224ReapplyPending = 1; // start over on the next step
    }
    return;
  }
  const uint8_t tier = ch224ProbeTier;
  if (tier == 0 || (xTaskGetTickCount() - ch224ProbeStart) < CH224_SETTLE_TICKS) {
    return;
  }
  const uint16_t vinX10 = getInputVoltageX10(getSettingValue(SettingsOptions::VoltageDiv), 0);
  if (vinX10 >= (uint16_t)tier * 9) {
    ch224ProbeTier = 0;
    ch224SetActive(tier);
    return;
  }
  switch (tier) {
  case 20:
    ch224StartProbe(15);
    break;
  case 15:
    ch224StartProbe(12);
    break;
  case 12:
    ch224StartProbe(9);
    break;
  default:
    // Nothing usable: heating stays blocked, try again later
    ch224ProbeTier = 0;
    ch224SetActive(0);
    ch224RetryAt = xTaskGetTickCount() + CH224_RETRY_TICKS;
    if (ch224RetryAt == 0) {
      ch224RetryAt = 1;
    }
    break;
  }
}
#endif /* POW_CH224 */

// #include "Pins.h"
// #include "QC3.h"
// #include "Settings.h"
// #include "USBPD.h"
// #include "configuration.h"
// #include "stm32f1xx_hal.h"
void power_check() {
#ifdef POW_CH224
  ch224ProbeStep();
#endif
  // #ifdef POW_PD
  //   // Cant start QC until either PD works or fails
  //   if (!USBPowerDelivery::negotiationComplete()) {
  //     return;
  //   }
  //   if (USBPowerDelivery::negotiationHasWorked()) {
  //     return; // We are using PD
  //   }
  // #endif
  // #ifdef POW_QC
  //   QC_resync();
  // #endif
}

bool getIsPoweredByDCIN() {
  // #if defined(MODEL_TS80) + defined(MODEL_TS80P) > 0
  //   return false;
  // #endif
  // #ifdef MODEL_TS101
  //   // TODO have to check what we are using
  //   return HAL_GPIO_ReadPin(DC_SELECT_GPIO_Port, DC_SELECT_Pin) == GPIO_PIN_SET;
  // #endif
  // #ifdef MODEL_TS100
  //   return true;
  // #endif
  return true;
}
