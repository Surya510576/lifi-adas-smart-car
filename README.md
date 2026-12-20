# Li-Fi ADAS Smart Car

A smart car prototype exploring Li-Fi concepts and advanced driver-assistance features with an Arduino-based sensor and control system.

[Project report](lifi-vehicle-safety-report.pdf) | [Arduino sketch](333.ino)

![Vehicle prototype](vehicle-prototype.png)

## Introduction

The report addresses driver awareness and reaction time by combining sensing,
communication, warnings and event recording in one embedded prototype.
An Arduino Mega 2560 coordinates the sensors and modules.

Ultrasonic sensors detect nearby obstacles and threshold-based responses
provide visual and audible feedback. Rear LEDs use PWM for proximity indication.
The report also explores light-based vehicle communication using LDR modules.
Its smart black box concept pairs an SD card with a real-time clock to record
events for later analysis. Temperature monitoring, an I2C display and
Bluetooth control bring these functions together in the prototype.

In the included sketch, LDR readings trigger light-intensity alerts while
Bluetooth commands control the vehicle. A complete Li-Fi data protocol
is not present in the sketch.

## Features

 - Four ultrasonic sensors monitor all four sides.
 - Distance warnings and obstacle alerts use the LCD and buzzer.
 - Close-obstacle handling calls the motor-stop function.
 - Two LDR inputs provide front and rear light-intensity alerts.
 - A DHT22 supplies temperature readings for a high-temperature alert.
 - The RTC and SD card support timestamped event logging.
 - Bluetooth commands operate movement, lights and the horn.
 - A touch input mutes the current buzzer alert.
## Hardware

 The sketch uses an Arduino Mega 2560 and the following components:

  - Motor driver and motors
  - Four ultrasonic sensors
  - Two LDR inputs and a DHT22 sensor
  - 16x2 I2C LCD and DS3231 real-time clock
  - SD card module and Bluetooth serial module
  - Buzzer, touch sensor, front/rear lights and tail LEDs
  - Suitable power supply and wiring
## Pin map

These are the pin constants in `333.ino`:
| Component | Pins or interface |
| --- | --- |
| Motor driver IN1–IN4 | 26, 27, 28, 29 |
| Motor enables ENA / ENB | 5 / 6 |
| Front ultrasonic TRIG / ECHO | 30 / 31 |
| Back ultrasonic TRIG / ECHO | 32 / 33 |
| Left ultrasonic TRIG / ECHO | 34 / 35 |
| Right ultrasonic TRIG / ECHO | 36 / 37 |
| DHT22 | 44 |
| Front / back LDR | A0 / A2 |
| Front / back LEDs | 48 / 49 |
| Left / right tail LEDs | 2 / 3 |
| Buzzer / touch | 42 / 43 |
| SD card chip select | 53 |
| LCD / RTC | I2C; LCD address 0x27 |
| Bluetooth | Serial1, 9600 baud |

## Software and setup

Install Arduino IDE and a Mega board package.
The sketch includes Wire, SPI and SD, plus these libraries:
LiquidCrystal_I2C, RTClib and DHT. Install compatible versions through
the IDE Library Manager, including any dependencies it requests.

 1. Download the repository files.
 2. Put `333.ino` in a folder named `333` and open it in Arduino IDE.
 3. Wire the components using the pin constants above and the report as a guide.
 4. Check power, common ground, sensor orientation and module voltage levels.
 5. Select Arduino Mega 2560 and the correct port, then compile and upload.
 6. Test sensors, display, logging and motor outputs with the vehicle raised.
## Bluetooth commands

The sketch reads single-character commands on Serial1 at 9600 baud.
| Command | Action |
| --- | --- |
| F | Forward |
| B | Backward |
| L | Turn left |
| R | Turn right |
| S | Stop motors |
| X / x | Lights on / off |
| Y | Sound the horn |

## Behavior and tuning

The sketch warns at distances from 15 cm up to, but not including, 20 cm.
A nonzero distance below 15 cm enters an obstacle branch and calls motor-stop,
unless the higher-priority temperature alert is active. A zero reading is ignored.
The high-temperature condition is set to above 60 °C.
The LDR threshold is 250; readings depend on the sensor circuit and lighting.
Adjust constants in the sketch for the hardware and test the resulting behavior.
Bluetooth movement commands can re-enable motors after alert handling, so the prototype
should not be treated as a fail-safe collision avoidance system.

 ## Repository contents

  - `333.ino` — Arduino sketch
  - `lifi-vehicle-safety-report.pdf` — project report
  - `vehicle-prototype.png` — prototype photo from the report
  - `README.md` — overview and setup notes
- `vehicle-output-readings.png` — example recorded data from the report

## Example output
The report includes SD-card records with event, distance, temperature and front/back intensity readings.
These are examples from the report, not a new test of the included sketch.

![Example SD-card output readings from the report](vehicle-output-readings.png)
