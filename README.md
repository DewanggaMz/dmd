# DMD32
A library for driving the Freetronics 512 pixel dot matrix LED display "DMD", a 32 x 16 layout using ESP8266 or ESP32.

This library is a fork of the original one [(DMD)](https://github.com/freetronics/DMD) modified to support ESP32 and ESP8266, including ESP32 Arduino core 3.x.

Default ESP32 pins:

| DMD signal | ESP32 GPIO |
| --- | --- |
| OE | 22 |
| A | 19 |
| B | 21 |
| CLK / SPI SCK | 18 |
| SCLK / LATCH | 2 |
| DATA / SPI MOSI | 23 |

Default ESP8266 pins:

| DMD signal | NodeMCU pin / GPIO |
| --- | --- |
| OE | D2 / GPIO4 |
| A | D0 / GPIO16 |
| B | D1 / GPIO5 |
| CLK / SPI SCK | D5 / GPIO14 |
| SCLK / LATCH | D6 / GPIO12 |
| DATA / SPI MOSI | D7 / GPIO13 |

You can override the pins by defining `PIN_DMD_nOE`, `PIN_DMD_A`, `PIN_DMD_B`, `PIN_DMD_CLK`, `PIN_DMD_SCLK`, and `PIN_DMD_R_DATA` before `#include <DMD32.h>` in your sketch. On ESP8266, hardware SPI works on HSPI pins, so `PIN_DMD_CLK` should remain GPIO14 and `PIN_DMD_R_DATA` should remain GPIO13 for best compatibility.

The connection between ESP32 and DMD display shown in the image below:






![](https://github.com/Qudor-Engineer/DMD32/blob/main/connection.png)



I changed the SPI to VSPI and used ESP32 hardware timer and more miner modifications.

#Unfortunately, this library is no longer maintained. If you face any problem you can fork it to do your modification.

Khudhur Alfarhan 
