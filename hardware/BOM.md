# Hardware & Wiring

## Bill of Materials
- Arduino Nano
- Sharp GP2Y1010AU0F optical dust sensor
- AHT10 temperature & humidity sensor (I2C, `0x38`)
- 0.96" SSD1306 OLED display (I2C, `0x3C`)
- 100 Ω and 47 Ω resistors (Sharp IR LED current limit / divider)
- Boost / step-up module (set to 5.1V output)
- 3.7V battery cell + charging module
- Rocker power switch
- 3D-printed enclosure (orange PLA, Bambu Lab P1S)

## Pinout / Wiring
| Component | Pin | Arduino Nano | Notes |
| --- | --- | --- | --- |
| Sharp GP2Y1010AU0F | Pin 5 (Vo, black) | `A0` | Analog dust voltage output |
| Sharp GP2Y1010AU0F | Pin 3 (LED, white) | `D2` | Active LOW pulse trigger |
| AHT10 | SDA / SCL | `A4` / `A5` | Shared I2C bus (`0x38`) |
| SSD1306 OLED | SDA / SCL | `A4` / `A5` | Shared I2C bus (`0x3C`) |
| Power rail | 5.1V / GND | `5V` / `GND` | Tuned boost module output |

## Notes
- `V_REF` in `firmware/air_monitor.ino` is set to `5.10` to match the measured boost converter output.
- If you swap in a different 5V supply, re-measure your rail with a multimeter and update `V_REF`.
