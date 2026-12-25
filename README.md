# Local Air Quality Monitor

Built this with Rhitam to get a working dust, temperature, and humidity monitor off the breadboard and into a usable enclosure. Mostly wanted hands-on practice with analog sensor readings, basic sensor math, and designing a tight 3D-printed case.

<img src="images/display_view.jpg" width="450" alt="Main Screen">

## What it does
- Reads raw voltage (`Vo`) from a Sharp optical dust sensor and converts it to µg/m³ and a rough AQI estimate.
- Reads temperature and humidity from an AHT10 over I2C to calculate dew point and heat index.
- Cycles through two OLED pages:
  - **1/2:** Live dust density, AQI, temp, humidity.
  - **2/2:** Peak dust reading, raw `Sharp Vo` voltage, heat index, dew point.
- Runs off a 3.7V cell stepped up to 5.1V, with a physical rocker switch and a recessed USB-C port.

## Parts used
- Arduino Nano
- Sharp optical dust sensor (100 Ω and 47 Ω resistors for the LED/divider circuit)
- AHT10 temp/humidity sensor
- 0.96" OLED display
- Boost/step-up module (tuned to 5.1V)
- 3.7V cell, rocker switch, USB-C cutout
- Enclosure printed in orange PLA Pro+ (Bambu Lab P1S)

## Photos
<p align="left">
  <img src="images/front_view.jpg" width="320" alt="Details Screen">
  <img src="images/side_angle.jpg" width="320" alt="Ports and Vents">
</p>

## Build notes
- Wired everything per `hardware/wiring_diagram.png`.
- Code is in `firmware/air_monitor.ino`. Flash it to an Arduino Nano using the Arduino IDE after installing Wire, AHT10, and your OLED library.
- *Known quirk:* Raw Sharp readings jump around a bit—still need to check them against a proper reference monitor and tune the smoothing.

## Wiring Diagram
<img src="hardware/wiring_diagram.jpg" width="550" alt="Wiring Diagram">


## Next steps
- Better noise filtering on `Vo`
- Basic calibration against a known reference
- Maybe log readings over time instead of just displaying live peaks
