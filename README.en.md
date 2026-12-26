# Retro Clock

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

Clock for the **LILYGO T-Display-S3** that switches between six vintage display technologies.

![All styles changing to 20:00](docs/img/retro-clock.gif)

**[Project page with browser installation](https://h0lzh0lz.github.io/esp32-retro-clock/?lang=en)** · **[Demo](https://h0lzh0lz.github.io/esp32-retro-clock/demo/?lang=en)**

> **Status:** firmware built, drawing code and web pages checked on a PC, but not yet tested on the board.

## Features

- time with or without seconds, 12 or 24 hours, weekday and date switchable separately
- style by button, in the browser or automatically (hourly, daily), LED with 16 or 7 segments, dot matrix in any colour
- sets itself over the internet, including daylight saving time; without internet it takes the time from your phone
- brightness and night dimming
- settings page with live picture, status and log, in German and English

| Split-flap | Nixie | VFD |
|---|---|---|
| ![Klappen](docs/img/klappen.png) | ![Nixie](docs/img/nixie.png) | ![VFD](docs/img/vfd.png) |
| **LED** | **LCD** | **Dot matrix** |
| ![LED](docs/img/led.png) | ![LCD](docs/img/lcd.png) | ![Punktmatrix](docs/img/punktmatrix.png) |

## Installation

1. Open the [project page](https://h0lzh0lz.github.io/esp32-retro-clock/?lang=en#installation) in Chrome or Edge on a PC, connect the board, “Install firmware”.
2. **Setting up Wi-Fi:** connect your phone to the Wi-Fi `Retro-Clock`, open `http://192.168.4.1` and choose your network. The page is then at `http://retro-clock.local`.

## Operation

| Button | short | long (0.7 s) |
|---|---|---|
| BOOT | next style | show Wi-Fi info, open setup Wi-Fi |
| KEY | date large for a few seconds | brightness |

## Building it yourself

```
pip install platformio==6.1.18 ziglang==0.15.2 pillow
pio run -t upload            # build and upload the firmware
bash tests/run.sh            # tests on a PC
bash tools/build_web.sh      # project page, demo and firmware into site/
python3 tools/make_gif.py    # pictures for this README
```

The drawing code in `src/clock` runs without hardware. A new style is one file with one class, see [`style.h`](src/clock/style.h).

## Origin and licenses

Own code: [MIT](LICENSE).

| Component | Purpose | License |
|---|---|---|
| [esp32-DigitalRain-Matrix](https://github.com/H0LZH0LZ/esp32-DigitalRain-Matrix) | Wi-Fi, settings page, project page, display setup taken from it | MIT |
| [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) | German version of the browser installer | MIT |
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | display driver | FreeBSD |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32) | basis of the firmware | LGPL 2.1 |
| [ESP Web Tools](https://github.com/esphome/esp-web-tools) | browser installation, translated | Apache 2.0 |
| [Barlow](https://github.com/jpt/barlow) | font on the display | SIL OFL 1.1 |
| Raleway | font of the web pages | SIL OFL 1.1 |
| [pool.ntp.org](https://www.ntppool.org/) | time | – |

Ideas only, no code taken: [TDisplayS3-FlipClock](https://github.com/southsko/TDisplayS3-FlipClock), [fakeNixie](https://github.com/owendrew/fakeNixie) (GPL 3.0).
