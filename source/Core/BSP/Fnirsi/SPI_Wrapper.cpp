/*
 * Software_I2C.h
 *
 *  Created on: 25 Jul 2020
 *      Author: Ralim, MrTick
 */
#include <string.h>
#include "SPI_Wrapper.hpp"
#include "BSP.h"
#include "Pins.h"
#include "configuration.h"
// #include "history.hpp"
#include "n32l40x.h"
#include <stdint.h>

#include "cmsis_os.h"

#define LCD_RST_LOW()   GPIO_ResetBits(LCD_Port, LCD_RESET_Pin)
#define LCD_RST_HIGH()  GPIO_SetBits(LCD_Port, LCD_RESET_Pin)
#define LCD_CS_LOW()    GPIO_ResetBits(LCD_Port, LCD_CS_Pin)
#define LCD_CS_HIGH()   GPIO_SetBits(LCD_Port, LCD_CS_Pin)
#define LCD_MODE_CMD()  GPIO_ResetBits(LCD_Port, LCD_CMD_Pin)
#define LCD_MODE_DATA() GPIO_SetBits(LCD_Port, LCD_CMD_Pin)

SemaphoreHandle_t FRToSSPI::xSemaphore = nullptr;
StaticSemaphore_t FRToSSPI::xSemaphoreBuffer;

static void _spiSendByte(uint8_t byte) {
  while (SPI_I2S_GetStatus(SPI1, SPI_I2S_BUSY_FLAG) == SET)
    ;
  SPI_I2S_TransmitData(SPI1, byte);
  while (SPI_I2S_GetStatus(SPI1, SPI_I2S_TE_FLAG) == RESET)
    ;
  while (SPI_I2S_GetStatus(SPI1, SPI_I2S_BUSY_FLAG) == SET)
    ;
}

// The LCD reset sequence also runs before FreeRTOS starts. Use a calibrated-enough
// busy wait there, but let the scheduler run during the longer LCD command delays
// once tasks are active.
static void lcdDelayMs(uint16_t milliseconds) {
  if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED) {
    delay_ms(milliseconds);
    return;
  }
  vTaskDelay(pdMS_TO_TICKS(milliseconds));
}

void FRToSSPI::sendByte(uint8_t byte) {
  LCD_CS_LOW();
  _spiSendByte(byte);
  LCD_CS_HIGH();
}

void FRToSSPI::sendCmd(uint8_t cmd) {
  LCD_MODE_CMD();
  sendByte(cmd);
  LCD_MODE_DATA();
}

void FRToSSPI::sendByteMutiple(uint8_t byte, size_t times) {
  LCD_CS_LOW();
  for (size_t i = 0; i < times; i++) {
    _spiSendByte(byte);
  }
  LCD_CS_HIGH();
}

void FRToSSPI::sendData(uint8_t *data, size_t length) {
  LCD_CS_LOW();
  for (size_t i = 0; i < length; i++) {
    _spiSendByte(data[i]);
  }
  LCD_CS_HIGH();
}

// Fast raw-byte blit for large transfers (e.g. the full-screen boot logo). Keeps the SPI
// TX pipeline full by waiting on TX-empty instead of BUSY, and writes the data register
// directly. Same technique as sendPixels; ~2.5x faster than the sendData/_spiSendByte
// path. Kept separate so the conservative sendData path (LCD init commands) is untouched.
void FRToSSPI::fastSend(const uint8_t *data, size_t length) {
  LCD_CS_LOW();
  for (size_t i = 0; i < length; i++) {
    while (!(SPI1->STS & SPI_I2S_TE_FLAG))
      ;
    SPI1->DAT = data[i];
  }
  while (!(SPI1->STS & SPI_I2S_TE_FLAG))
    ;
  while (SPI1->STS & SPI_I2S_BUSY_FLAG)
    ;
  LCD_CS_HIGH();
}

// Mono (1bpp) pages, i.e. the settings menus and everything not drawn by a colour page.
// Each set bit is a lit pixel. The panel runs with INVON, so the wire carries the inverse of the
// true colour. Classic UI: white on pure black like the Pinecil's OLED; colour-gauge UI: the
// gauge's navy background / off-white ink (LCD::palette2bpp[0] / [1]) so menus match it.
#if defined(COLOR_GAUGE_UI)
static constexpr uint16_t MONO_BG_TRUE  = 0x0862; // navy, matches LCD::palette2bpp[0]
static constexpr uint16_t MONO_INK_TRUE = 0xF77C; // off-white, matches LCD::palette2bpp[1]
#else
static constexpr uint16_t MONO_BG_TRUE  = 0x0000; // black
static constexpr uint16_t MONO_INK_TRUE = 0xFFFF; // white
#endif
static constexpr uint16_t MONO_BG_WIRE  = (uint16_t)~MONO_BG_TRUE;

static FRToSSPI::ColorZone colorZones[FRToSSPI::MAX_COLOR_ZONES];
static uint8_t             colorZoneCount   = 0;
static uint32_t            colorZoneSig     = 0;
static uint32_t            colorZoneSentSig = 0;

void FRToSSPI::clearColorZones() {
  colorZoneCount = 0;
  colorZoneSig   = 0;
}

void FRToSSPI::addColorZone(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint16_t rgb) {
  if (colorZoneCount >= MAX_COLOR_ZONES) {
    return;
  }
  colorZones[colorZoneCount++] = {x0, y0, x1, y1, rgb};
  // Cheap signature so a pure colour change (blink/flicker) still triggers a refresh
  colorZoneSig = (colorZoneSig * 31u) + ((uint32_t)x0 << 24 | (uint32_t)y0 << 16 | (uint32_t)rgb) + ((uint32_t)x1 << 8 | y1) + colorZoneCount;
}

static FRToSSPI::ColorZone prevColorZones[FRToSSPI::MAX_COLOR_ZONES];
static uint8_t             prevColorZoneCount = 0;
static bool                zoneTransition     = false;
static int16_t             zoneOldDx = 0, zoneOldDy = 0, zoneNewDx = 0, zoneNewDy = 0;

void FRToSSPI::snapshotColorZones() {
  memcpy(prevColorZones, colorZones, sizeof(colorZones));
  prevColorZoneCount = colorZoneCount;
}

void FRToSSPI::setZoneTransitionOffsets(int16_t oldDx, int16_t oldDy, int16_t newDx, int16_t newDy) {
  zoneTransition = true;
  zoneOldDx      = oldDx;
  zoneOldDy      = oldDy;
  zoneNewDx      = newDx;
  zoneNewDy      = newDy;
}

void FRToSSPI::endZoneTransition() {
  zoneTransition   = false;
  colorZoneSentSig = ~colorZoneSig; // force the next refresh to repaint with the final zones
}

bool FRToSSPI::colorZonesChanged() {
  if (colorZoneSig != colorZoneSentSig) {
    colorZoneSentSig = colorZoneSig;
    return true;
  }
  return false;
}

void FRToSSPI::sendPixels(uint8_t *data, size_t length, uint8_t y0) {
  // Zones that touch this 8-row strip, shifted along with the content during a transition
  // (old frame's zones by the old offset, new frame's by the new one). Static: GUI thread only.
  struct ActiveZone {
    int16_t  x0, y0, x1, y1;
    uint16_t rgb;
  };
  static ActiveZone active[MAX_COLOR_ZONES * 2];
  uint8_t           activeCount = 0;
  auto              consider    = [&](const ColorZone &z, int16_t dx, int16_t dy) {
    const int16_t zy0 = (int16_t)z.y0 + dy, zy1 = (int16_t)z.y1 + dy;
    const int16_t zx0 = (int16_t)z.x0 + dx, zx1 = (int16_t)z.x1 + dx;
    if (zy1 >= (int16_t)y0 && zy0 <= (int16_t)y0 + 7 && zx1 >= 0 && zx0 < (int16_t)length) {
      active[activeCount++] = {zx0, zy0, zx1, zy1, z.rgb};
    }
  };
  if (zoneTransition) {
    for (uint8_t z = 0; z < prevColorZoneCount; z++) {
      consider(prevColorZones[z], zoneOldDx, zoneOldDy);
    }
    for (uint8_t z = 0; z < colorZoneCount; z++) {
      consider(colorZones[z], zoneNewDx, zoneNewDy);
    }
  } else {
    for (uint8_t z = 0; z < colorZoneCount; z++) {
      consider(colorZones[z], 0, 0);
    }
  }
  LCD_CS_LOW();
  for (size_t x = 0; x < length; x++) {
    uint8_t tmp = data[x];
    for (uint8_t bit = 0; bit < 8; bit++) {
      uint16_t pix = MONO_BG_WIRE;
      if (tmp & 1) {
        uint16_t      ink = MONO_INK_TRUE;
        const int16_t y   = (int16_t)y0 + bit;
        const int16_t xs  = (int16_t)x;
        for (uint8_t k = 0; k < activeCount; k++) {
          const ActiveZone &cz = active[k];
          if (xs >= cz.x0 && xs <= cz.x1 && y >= cz.y0 && y <= cz.y1) {
            ink = cz.rgb;
          }
        }
        pix = (uint16_t)~ink; // INVON: the wire carries the inverse of the true colour
      }
      tmp >>= 1;
      while (!(SPI1->STS & SPI_I2S_TE_FLAG))
        ;
      SPI1->DAT = (uint8_t)(pix >> 8);
      while (!(SPI1->STS & SPI_I2S_TE_FLAG))
        ;
      SPI1->DAT = (uint8_t)(pix & 0xFF);
    }
  }
  while (!(SPI1->STS & SPI_I2S_TE_FLAG))
    ;
  while (SPI1->STS & SPI_I2S_BUSY_FLAG)
    ;
  LCD_CS_HIGH();
}

void FRToSSPI::sendCmdChain(const FRToSSPI::SPI_CMD *commands, size_t length) {
  for (size_t i = 0; i < length; i++) {
    FRToSSPI::sendCmd(commands[i].cmd);
    if (commands[i].type == FRToSSPI::SPI_CMD_PAYLOAD) {
      sendData(commands[i].data, commands[i].len);
    } else if (commands[i].type == FRToSSPI::SPI_CMD_DELAY_MS) {
      lcdDelayMs(commands[i].len);
    }
  }
}

// TODO: move it elsewhere
void FRToSSPI::sendLcdReset(void) {
  LCD_RST_HIGH();
  lcdDelayMs(10);
  LCD_RST_LOW();
  lcdDelayMs(10);
  LCD_RST_HIGH();
  lcdDelayMs(120);
}

bool FRToSSPI::lock() {
  if (xSemaphore == nullptr) {
    return false;
  }
  return xSemaphoreTake(xSemaphore, TICKS_SECOND) == pdTRUE;
}

void FRToSSPI::unlock() {
  if (xSemaphore == nullptr) {
    return;
  }
  xSemaphoreGive(xSemaphore);
}

void FRToSSPI::init() { sendLcdReset(); }
