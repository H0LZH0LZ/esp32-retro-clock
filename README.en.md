# Retro Clock

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

Clock for the **LILYGO T-Display-S3** that switches between nine styles.

<img src="docs/readme/retro-clock-en.gif" width="400" alt="All styles changing to 8:00 PM">

**[Project page with browser installation](https://h0lzh0lz.github.io/esp32-retro-clock/?lang=en)** · **[Demo](https://h0lzh0lz.github.io/esp32-retro-clock/demo/?lang=en)**

> **Status:** firmware built, drawing code and web pages checked on a PC, but not yet tested on the board.

## Features

- time with or without seconds, 12 or 24 hours, weekday and date switchable separately
- style by button, in the browser or automatically (hourly, daily), tick the ones that take part, LED with 7 or 16 segments, split-flap, dot matrix and circuit board in any colour
- sets itself over the internet, including daylight saving time; without internet it takes the time from your phone
- brightness with a soft transition into the night, completely off if you like
- alarm and timer with a flashing display
- settings page with live picture, status and log, in German and English, with a password if you like

<!-- Fixed column width: in a Markdown table the pictures end up in different sizes on a phone -->
<table>
<tr>
<td align="center" width="50%"><b>Split-flap</b><br><img src="docs/readme/klappen-en.png" width="400" alt="Split-flap"></td>
<td align="center" width="50%"><b>Nixie</b><br><img src="docs/readme/nixie-en.png" width="400" alt="Nixie"></td>
</tr>
<tr>
<td align="center" width="50%"><b>VFD</b><br><img src="docs/readme/vfd-en.png" width="400" alt="VFD"></td>
<td align="center" width="50%"><b>LED</b><br><img src="docs/readme/led-en.png" width="400" alt="LED"></td>
</tr>
<tr>
<td align="center" width="50%"><b>LCD</b><br><img src="docs/readme/lcd-en.png" width="400" alt="LCD"></td>
<td align="center" width="50%"><b>Dot matrix</b><br><img src="docs/readme/punktmatrix-en.png" width="400" alt="Dot matrix"></td>
</tr>
<tr>
<td align="center" width="50%"><b>Word clock</b><br><img src="docs/readme/wortuhr-en.png" width="400" alt="Word clock"></td>
<td align="center" width="50%"><b>Power meter</b><br><img src="docs/readme/stromzaehler-en.png" width="400" alt="Power meter"></td>
</tr>
<tr>
<td align="center" colspan="2"><b>Circuit board</b><br><img src="docs/readme/platine-en.png" width="400" alt="Circuit board"></td>
</tr>
</table>

## Installation

**Quick start:** two pages for printing, [English](docs/Quick-start.pdf) and [German](docs/Schnellstart.pdf)

- **In the browser (easiest):** open the [project page](https://h0lzh0lz.github.io/esp32-retro-clock/?lang=en#installation) in Chrome or Edge on a PC, connect the board, “Install firmware”. When updating, leave the erase box unticked to keep your settings.
- **Arduino IDE:** unpack [RetroClock.zip](https://h0lzh0lz.github.io/esp32-retro-clock/arduino/RetroClock.zip), open `RetroClock/RetroClock.ino`. Install “esp32 by Espressif” in the Boards Manager (checked with 3.3.12) and *LovyanGFX* 1.3.1 in the Library Manager. Board *LilyGo T-Display-S3*, *USB CDC On Boot*: *Enabled*, upload.
- **PlatformIO:** clone the repository, then `pio run -t upload`.

Board not detected? Hold `BOOT`, press `RST`, release `BOOT` and try again.

### Set up

Connect your phone to the Wi-Fi `Retro-Clock`, open `http://192.168.4.1` and choose your network. The page is then at `http://retro-clock.local`.

## Operation

| Button | short | long (0.7 s) |
|---|---|---|
| BOOT | next style that is switched on | show Wi-Fi info, open setup Wi-Fi |
| KEY | date large for a few seconds | brightness |

When the alarm rings the display flashes brightly, as the board has no speaker. `BOOT` switches it off, `KEY` delays it by 9 minutes, after 5 minutes it stops by itself. While the timer is running, a short press on `KEY` switches between timer and time. If the display is completely off at night, the first button press only switches it on for 10 seconds.

### Settings in the browser

In your home network at `http://retro-clock.local`, in the setup Wi-Fi at `http://192.168.4.1`. Without a board you can try everything in the [demo](https://h0lzh0lz.github.io/esp32-retro-clock/demo/?lang=en). Several boards on the same network number themselves: the first is called `retro-clock-1.local`, the second `retro-clock-2.local`. The first one also answers to `retro-clock.local`.

| Setting | Meaning | Default |
|---|---|---|
| Look like | split-flap, Nixie, VFD, LED, LCD, dot matrix, word clock, power meter or circuit board | split-flap |
| Styles switched on | tick each style, only these are shown by BOOT and the automatic change | split-flap, Nixie, LCD |
| Segments per digit | LED only: 7 or 16 | 7 |
| Primary colour | split-flap: the flaps; dot matrix: the lit dots; circuit board: the board. Eight colours or your own | black, amber, blue |
| Secondary colour | split-flap: digits and text; dot matrix: background; circuit board: lights | automatic |
| Flip through the values in between | split-flap only: from 5 through 6, 7, 8, 9 to 0, like at the station | on |
| Run through all digits | Nixie only: once, shortly after the hour | on |
| Change style automatically | off, hourly or daily | off |
| Seconds | on or off, not with the word clock | off |
| Weekday | on or off, not with LED and word clock | on |
| Date | on or off, not with the word clock | on |
| Hours | 24 or 12 hours | 24 |
| Leading zero | 08:15 instead of 8:15 | on |
| Blinking colon | not with split-flap and power meter, there it is painted on | on |
| Date format | by language or fixed: 25.12.26, 25/12/26, 12/25/26, 26-12-25 | by language |
| Language on the display | German or English | German |
| Turn the display by 180° | for the USB socket on the other side | off |
| Brightness | 5 to 100 % | 80 % |
| Dim at night | with start, end and its own brightness (0 to 100 %, 0 = display off) | off; 22:00 to 6:00, 10 % |
| Soft transition | how long the brightness glides at the start and end of the night (0 to 120 minutes) | 30 minutes |
| Alarm | time and weekdays; without a day it rings once | off; 7:00 |
| Timer | 1 to 599 minutes, the display counts down | 10 minutes |
| Time zone | 24 zones, daylight saving time changes by itself | Europe/Berlin |
| Time server (NTP) | your own server is possible, e.g. the router | de.pool.ntp.org |
| Name in the network | address of the page, always followed by `.local` | retro-clock |
| Password of the page | at least 4 characters, empty = none | none |

Everything takes effect at once and stays saved. The page also shows a live picture of the display, the status and a log. “Settings to defaults” keeps Wi-Fi, network name and time server, “Delete everything” does not.

**Wi-Fi:** up to 8 networks can be saved, the board picks the strongest. The ESP32 only supports 2.4 GHz. You can set a password for the setup Wi-Fi (8 to 63 characters). Forgotten? Long-press `BOOT`, the display shows it.

**Security:** You can protect the settings page with a password; by default anyone on the same Wi-Fi can open it. Forgotten? Long-press `BOOT` and connect to the setup Wi-Fi, it works there without one; so give the setup Wi-Fi a password too. The password is sent unencrypted over the Wi-Fi, so do not use an important one. The page never shows saved Wi-Fi passwords.

## Hardware

You only need the [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) and a USB-C data cable, no wiring. The AMOLED, Pro and Long versions are **not suitable**, they have different displays. The touch version should work, but the touch screen is not used.

| | |
|---|---|
| Chip | ESP32-S3R8, 16 MB flash, 8 MB PSRAM |
| Display | 1.9″ LCD, ST7789, 320 × 170 pixels, 8-bit parallel bus |
| Data D0 to D7 | GPIO 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | GPIO 8 / 9 / 7 / 6 / 5 |
| Backlight / display power | GPIO 38 / 15 |
| Buttons BOOT / KEY | GPIO 0 / 14 |

## How it works

The drawing code in `src/clock` knows neither Arduino nor Wi-Fi. It writes into a frame buffer of 320 × 170 pixels. The same files run on the board, in the tests on a PC and as WebAssembly on the project page.

There are no image files: Nixie wires and segments are calculated from strokes, including their glow, when a style is switched on. Per frame the light is only added up and coloured.

Display and buttons run on one processor core, Wi-Fi and the settings page on the other. That keeps the animation smooth during a request.

A new style is one file with one class, see `src/clock/style.h`.

## Troubleshooting

| Problem | Fix |
|---|---|
| No port to choose | Hold `BOOT`, tap `RST`, release `BOOT` and try again. Otherwise try another USB cable, some only charge. |
| Display stays dark after installing | Press `RST` or unplug the board briefly. |
| Only dashes or nothing instead of the time | The clock does not know the time yet: set up Wi-Fi or use **Take the time from this device** on the settings page. Nixie stays dark until then. |
| Time is off by hours | Check the time zone on the settings page. |
| Picture glitches | Lower `LCD_FREQ` in `src/board.h` to 16000000. |
| Without internet the clock is wrong after a power cut | The board has no backup battery for the time. Either set up Wi-Fi or take the time from your phone again. |
| `retro-clock.local` does not open | Long-press `BOOT` and enter the IP address shown in the browser. Some routers and guest networks block `.local` names. |
| Your home network is not in the list | The ESP32 only supports 2.4 GHz. Check on the router whether this band is switched on. |

## Building it yourself

```
pip install platformio==6.1.18 ziglang==0.15.2 pillow
pio run -t upload            # build and upload the firmware
bash tests/run.sh            # tests on a PC
bash tools/build_web.sh      # project page, demo and firmware into site/
python3 tools/make_gif.py    # pictures for this README
```

The drawing code in `src/clock` runs without hardware. A new style is one file with one class, see [`style.h`](src/clock/style.h).

### Structure

| Path | Content |
|---|---|
| `src/clock/` | drawing code without hardware: `clock` sequence, `style_*` one style each, `canvas` and `light` drawing and glow, `settings.h` settings |
| `src/` | firmware: `main` start and tasks, `net` Wi-Fi, `web` interface, `button` buttons, `board.h` pins, `timezones.h` time zones |
| `web/` | settings page, project page, ESP Web Tools, simulated device for the demo |
| `emu/` | connects the drawing code to the pages as WebAssembly |
| `tests/`, `tools/` | tests on a PC, building pages, fonts and pictures |

### Version

The first digit shows the status: `0` not yet tested on the board, `1` tested, `2` tested and based on someone else’s project. The middle one counts larger changes, the last one smaller ones. It counts by itself: every commit that changes code or web pages raises it by one, pure text and documentation changes do not. For a larger change, set the base version `FIRMWARE_VERSION` in `src/config.h` by hand, for example to `1.3.0`. `python3 tools/version.py` shows the current number. On the device it is listed under “Status” on the settings page and in the Wi-Fi info on the display (hold `BOOT`).

## Origin and licenses

Own code: [MIT](LICENSE).

| Component | Purpose | License |
|---|---|---|
| [esp32-DigitalRain-Matrix](https://github.com/H0LZH0LZ/esp32-DigitalRain-Matrix) | Wi-Fi, settings page, project page, display setup taken from it | MIT |
| [esp32-mini-cpu](https://github.com/H0LZH0LZ/esp32-mini-cpu) | German version of the browser installer | MIT |
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | display driver | FreeBSD |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32) | basis of the firmware | LGPL 2.1 |
| [ESP Web Tools](https://github.com/esphome/esp-web-tools) | browser installation, translated | Apache 2.0 |
| [Barlow](https://github.com/jpt/barlow) | font of the clocks on the display | SIL OFL 1.1 |
| Raleway | font of the web pages and of the texts on the display (Wi-Fi info, alarm, timer) | SIL OFL 1.1 |
| [pool.ntp.org](https://www.ntppool.org/) | time | – |

Ideas only, no code taken: [TDisplayS3-FlipClock](https://github.com/southsko/TDisplayS3-FlipClock), [fakeNixie](https://github.com/owendrew/fakeNixie) (GPL 3.0), [PCBClock](https://github.com/VolosR/PCBDesignClock) by VolosR (look of the circuit board).
