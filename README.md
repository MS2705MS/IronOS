# IronOS for the FNIRSI HS-02B

Custom [IronOS](https://github.com/Ralim/IronOS) firmware for the **FNIRSI HS-02B** USB-C soldering iron.
It is based on the HS-02 port by [bugparty](https://github.com/bugparty/IronOS) and adds a classic
IronOS look with colour accents, selectable USB-PD voltage, a three-button layout and a power and
temperature calibration measured on real hardware.

![HS-02B screens](docs/assets/hs02b/overview.png)

> [!NOTE]
> The screen images are pixel renders of the firmware's drawing code, not photos.

> [!WARNING]
> This is an unofficial hobby firmware, tested on **one** HS-02B with an F210 tip.
> Flashing it is at your own risk. You can always go back to the stock firmware through the
> bootloader (see [Installation](#installation)).

## Soldering screen

The default (detailed) soldering screen shows the following:
- **Top row:** the set temperature on the left, the supply type on the right.
- **Middle:** the large tip temperature, with input voltage, live power and the time until sleep beside it.
- **Bottom:** a bar of the power drawn now.
- **Colours:**
  - The tip temperature is orange while heating up and green at the set point. In boost it flickers in flame colours.
  - While cooling down to a lower set point it turns white and a snowflake appears.
  - Power and bar are green below 50 % of the available power, yellow up to 80 %, red above.

<table>
  <tr>
    <td align="center"><img src="docs/assets/hs02b/solder_heating.png" width="400" alt="Heating up: 247 °C in orange, 56.1 W in red, full red power bar"><br>Heating up</td>
    <td align="center"><img src="docs/assets/hs02b/soldering.png" width="400" alt="At the set point: 320 °C in green, 18.5 W, green power bar"><br>At the set point</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/assets/hs02b/boost.png" width="400" alt="Boost: arrow symbol, 400 °C in flame colour, 52.0 W"><br>Boost (held tip-side button)</td>
    <td align="center"><img src="docs/assets/hs02b/solder_cooling.png" width="400" alt="Cooling down: 342 °C in white, set 300 °C, snowflake, 0.0 W"><br>Cooling down to a lower set point</td>
  </tr>
</table>

## Features

**Screens**
- Classic IronOS screens: white on black, like the Pinecil.
- Menu entries are written out in full in English and German ("Sleep temperature" instead of "Sleep temp").
- Colour accents:

  | Screen | Colour accents |
  |---|---|
  | Soldering | Tip temperature colour shows the state: green at the set point, orange while heating up, white while cooling down. |
  | Boost | Flickering flame colours. |
  | Soldering, power | Power bar and live wattage, coloured by load. |
  | Idle, tip at 50 °C or hotter | Temperature blinks blue and a "Caution: hot!" line flashes red and orange. The detailed idle screen also shows a large snowflake. |
  | Idle and soldering | PD voltage tier shown in colour: 20 V green, 15 V and 12 V yellow, 9 V orange. |

- Below 50 °C the tip shows **"<50°C"** ("<122°F" in Fahrenheit): the thermocouple cannot resolve lower temperatures on this hardware.
- Colours slide along with the content during menu transitions.

**Power supply**
- **USB-PD voltage selection:** Auto, 9 V, 12 V, 15 V or 20 V, through the CH224K PD chip.
  - Every tier is checked on the measured input voltage before it is used. If the supply cannot provide it, the firmware falls back to the next lower tier.
  - Auto picks the highest working tier.
  - Without PD the iron stays at 1 W and retries every 5 s.
- **Power caps per tier:** the firmware assumes the 3 A that almost every PD supply delivers:

  | Tier | 9 V | 12 V | 15 V | 20 V |
  |---|---|---|---|---|
  | Cap | 25 W | 34 W | 43 W | 58 W |

- **Power limit:** the menu setting is 40 W by default and goes up to 65 W. The lower of this limit and the tier cap applies,
  so raise it to use the full 58 W at 20 V.

**Calibration** (measured on one HS-02B)
- **Power:** tip resistance 2.1 Ω plus a heater turn-off compensation. The displayed power matches a USB-C power meter within ±1 W.
- **Tip temperature:** a correction table from a tip-thermometer run, within about ±3 °C between 200 and 400 °C.
- **Low set points:** a power cap below about 200 °C reduces overshoot.
- **High set points:** the port's slow temperature ramp above 350 °C is switched off on the B, so 400 °C is reached quickly.

**Safety**
- Maximum set temperature is 400 °C; boost is limited to 400 °C.
- A thermal-runaway warning screen is shown.
- Settings with a restricted range (boost, sleep temperature, units) can no longer be stepped out of range with the DOWN key.

## Buttons

**Home and soldering screens**

| Button | Home screen | Soldering |
|---|---|---|
| **Button next to the tip** (DOWN) | Heat; hold for boost | Temperature adjust; hold for boost |
| **Upper button** (UP) | Temperature adjust | Temperature adjust; hold to return home |
| **OK** | Settings menu | Temperature adjust |
| **OK long** | Debug screen | Back to home |
| **UP + DOWN** | – | Back to home; hold to lock / unlock the keys |

The key lock is off by default. Turn it on with "Allow locking buttons" in the settings.

**Settings menu**

| Button | Choosing a group | Inside a group |
|---|---|---|
| **DOWN** | Next group | Decrease value |
| **UP** | Previous group | Increase value |
| **OK** | Open group | Next entry |
| **OK long** or **UP + DOWN** | Back to home | Back to the groups |

In temperature adjust, UP raises and DOWN lowers the temperature. OK confirms.
The − and + symbols follow the display rotation, so each one is on the side of its button.

## Installation

1. Hold **OK** and plug the iron into a PC.
2. A USB drive named **BOOTLOADER** appears; it contains an empty `READY.TXT`.
3. Download `HS02B_EN_firmware.bin` (English) or `HS02B_DE_firmware.bin` (German) from the
   [latest release](https://github.com/MS2705MS/IronOS/releases/latest) and copy it onto the drive. The bootloader waits about 40 s.
4. The iron restarts with the new firmware. If the drive is still there after about 15 s, unplug the iron and repeat.

Your settings are kept between updates. If a new version changes a setting, the iron shows
"Some settings were reset!" once. To return to the stock firmware, copy the original FNIRSI `.bin` the same way.

## Building

Requirements:
- [Arm GNU Toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) (tested with 14.2)
- `make`
- Python 3

```sh
cd source
make model=HS02B firmware-EN    # or firmware-DE, firmware-FR, ...
```

The output goes to `source/Hexfile/HS02B_EN_firmware.bin`.

Windows notes:
- Set `PYTHONUTF8=1` so the translation generator reads the language files as UTF-8.
- Add `HOST_PYTHON=python` if there is no `python3` on the path.

## Known limitations

- **One unit only:** the calibration was measured on one HS-02B with an F210 tip. Other units or tips may differ by a few degrees.
- **Low temperatures:** the HS-02B has no cold-junction sensor, and its thermocouple signal is about 0.5 ADC counts per °C. Below about 50 °C the temperature is therefore an estimate. Low set points regulate less precisely than the soldering range.
- **No PD feedback:** the CH224K reports nothing back to the MCU. The firmware cannot read the supply's current rating, so it assumes 3 A per tier. Lower the power limit in the menu for weaker supplies.
- **Thermal runaway:** IronOS's generic thermal-runaway detection rarely triggers on this board. The hard cut-off when the thermocouple reading saturates works.
- **Languages:** only English and German are adapted to this display and checked on the device. The other languages build,
  but many of their texts are cut off.
- **Cold junction calibration:** the menu entry is hidden on the B because it has no effect there.
- **HS-02A:** the A still builds (`model=HS02`), but the changes in this fork were only tested on the B.

## Questions and bug reports

Please open an [issue](https://github.com/MS2705MS/IronOS/issues) in this repository. For bugs, include:
- the firmware version and language (shown on the debug screen: hold **OK** on the home screen)
- your power supply and the USB-PD voltage setting
- the tip you use

Please do not report problems with this build to the original IronOS project.

## Credits

- [Ralim/IronOS](https://github.com/Ralim/IronOS): the original firmware and its contributors.
- [bugparty/IronOS](https://github.com/bugparty/IronOS): the FNIRSI HS-02 port this fork builds on.
- [PanKleszcz/IronOS](https://github.com/PanKleszcz/IronOS) and [ok2cm/IronOS](https://github.com/ok2cm/IronOS): earlier HS-02 work.

This firmware was developed with the help of Claude (Anthropic's AI assistant).
The maintainer tested all changes on real hardware (one HS-02B unit).

## License

The firmware is licensed under the [GNU GPLv3](LICENSE); modifications in this fork use the same licence.
Bundled third-party components keep their own licences:

| Component | Licence |
|---|---|
| FreeRTOS | MIT |
| Nation N32L40x drivers | see the file headers |
| Inter digit subset | SIL OFL 1.1, see [LICENSES/OFL-1.1-Inter.txt](LICENSES/OFL-1.1-Inter.txt) |
| Fusion Pixel Font | SIL OFL 1.1, see [LICENSES/OFL-1.1-FusionPixelFont.txt](LICENSES/OFL-1.1-FusionPixelFont.txt) |
| Boot logo | Own "IronOS" wordmark set in Inter (SIL OFL 1.1); replaces the FNIRSI logo the earlier port took from the stock firmware |

FNIRSI is a trademark of its owner. This project is not affiliated with FNIRSI.
