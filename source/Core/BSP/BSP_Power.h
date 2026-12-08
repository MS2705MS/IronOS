#include "stdint.h"
/*
 * BSP_Power.h -- Board Support for Power control
 *
 * These functions are hooks used to allow for power control
 *
 */

#ifndef BSP_POWER_H_
#define BSP_POWER_H_
#include "Types.h"
#include "configuration.h"

#ifdef __cplusplus
extern "C" {
#endif

// Called periodically in the movement handling thread
// Can be used to check any details for the power system
void power_check();

// Returns the tip resistance in x10 ohms, so 7.5 = 75; 14=140 etc
uint8_t getTipResistanceX10();

uint16_t getTipThermalMass();
uint16_t getTipInertia();

TemperatureType_t getCustomTipMaxInC();

#ifdef POW_CH224
#define CH224_AUTO 0 // QCIdealVoltage value meaning "pick the highest tier the supply delivers"
// Snap a stored setting to CH224_AUTO or a supported CH224K tier (9/12/15/20V), rounding down
uint8_t ch224SnapVoltage(uint16_t volts);
// Apply SettingsOptions::QCIdealVoltage: fixed tier, or start the auto probe (20->15->12->9V)
void ch224ApplyVoltageSetting();
// Tier in use (0 = none yet / no PD) and whether the auto probe is still running
uint8_t ch224ActiveVoltage();
uint8_t ch224IsProbing();
#endif

#ifdef __cplusplus
}
#endif

#endif
