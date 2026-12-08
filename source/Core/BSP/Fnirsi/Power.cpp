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

// Supply power cap per tier. Below 20V almost every PD supply is limited to 3A, so cap at
// 3A * V minus 2W headroom; at 20V leave it to the user's power limit (supplies range 2.25-5A).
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
    powerSupplyWattageLimit = 0;
    break;
  default:
    powerSupplyWattageLimit = 1;
    break;
  }
}

static void ch224StartProbe(uint8_t tier) {
  ch224ProbeTier  = tier;
  ch224ProbeStart = xTaskGetTickCount();
  ch224SetPins(tier);
}

void ch224ApplyVoltageSetting() {
  const uint8_t volts = ch224SnapVoltage(getSettingValue(SettingsOptions::QCIdealVoltage));
  if (volts == CH224_AUTO) {
    ch224SetActive(0); // no heating while probing (<= ~3s)
    ch224StartProbe(20);
  } else {
    ch224ProbeTier = 0;
    ch224SetPins(volts);
    ch224SetActive(volts);
  }
}

uint8_t ch224ActiveVoltage() { return ch224Active; }
uint8_t ch224IsProbing() { return ch224ProbeTier != 0 ? 1 : 0; }

// Auto mode: request 20V, then 15/12/9V, and keep the highest tier that is actually measured
// on VBUS (>= 90% of nominal). Called every ~50ms from the POW thread via power_check().
static void ch224ProbeStep() {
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
    // Nothing usable (no PD source): stay at 9V request, heating stays blocked
    ch224ProbeTier = 0;
    ch224SetActive(0);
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
