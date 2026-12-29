# HamOS 25 for the ATS25 Ultra

**English** · [Español](README.es.md)

Free firmware for the BULOTI ATS25 Ultra, with a waterfall, a needle meter and decoders for CW, RTTY, Hell, SSTV, fax, FT8, FT4 and JT65. In Spanish and English.

**[Install HamOS 25 from the web](https://pablitous.github.io/HamOS25/)** · [Try the simulator](https://pablitous.github.io/HamOS25/simulador.html) · [Download the latest release](https://github.com/pablitous/HamOS25/releases/latest)

| | |
|---|---|
| ![Main screen with the audio waterfall](docs/img/principal.png) | ![Enlarged waterfall](docs/img/cascada.png) |
| ![Band scan](docs/img/barrido.png) | ![FT8 messages received on 40 meters](docs/img/ft8.png) |
| ![Needle meter](docs/img/aguja.png) | ![Oscilloscope](docs/img/osciloscopio.png) |
| ![Picture received over SSTV](docs/img/en/sstv.png) | ![Band selection](docs/img/bandas.png) |
| ![Decoder selection](docs/img/en/decodificadores.png) | ![Menu](docs/img/menu.png) |
| ![Information screen](docs/img/info.png) | ![Startup screen](docs/img/en/inicio.png) |

The screenshots come from a real ATS25 Ultra, except for SSTV, the decoder list and the startup screen, which come from the simulator.

## Installing the firmware

You need Chrome or Edge on a computer and a USB data cable. The web page opens in English; the button at the top right switches it to Spanish.

1. Go to **https://pablitous.github.io/HamOS25/**.
2. Turn the radio on, plug it in over USB and click **Connect the radio**.
3. Click **Make the backup**. When it finishes, a `.bin` file with the full memory is downloaded. Keep it in two places, don't rename it, and don't publish it: it may include the activation and Wi-Fi passwords.
4. Click **Install HamOS 25** and wait for it to finish without unplugging the radio.

The radio starts in English; to switch to Spanish, go to **Menu > Language**. If it already runs HamOS 25, your language, settings, memories and Wi-Fi networks are kept. You can also restore the backup from the same page to go back to the previous firmware.

## Contents

| Folder or file | What it is |
|---|---|
| `simulador.html` | HamOS 25 in the browser, without the radio |
| `web/index.html` | Web page for backups, firmware installation and the live radio screen |
| `firmware/` | C++ code |
| `docs/` | Radio details and pin map |
| `CHANGELOG.md` | Changes in each version |

## Simulator

Open the [simulator](https://pablitous.github.io/HamOS25/simulador.html), or double-click `simulador.html`. It uses the same screen code as the radio, with made-up signals. It opens in English; switch to Spanish with the button at the top or from the radio's own menu.

## More about the web page

It also works offline: open `web/index.html` in Chrome or Edge. In that case the button that installs the latest version does not appear.

**Write to the radio** is enabled once you have a backup. Use it to restore that backup or to install a full image from a single `.bin`.

**Radio screen** only works with HamOS 25 installed. It shows the screen live over the cable (since version 0.4), takes PNG screenshots and records video without audio. It also lets you control the radio with the mouse or keyboard.

## Bands

In **Bands**, tap **Edit** and then the band. You can change its name, mode, limits and step. **Back to the original** restores that band, and **Originals** restores all of them.

## Decoders

They are in **Menu > Decode**. The first button at the bottom shows which one is in use: tap it to move to the next one, or hold it to open the list.

## FT8, FT4 and JT65

Choose **FT8**, **FT4** or **JT65** from the decoder list. The radio switches by itself to USB (upper sideband) and to the usual frequency for that mode. **Next band** moves to the next one and, if you hold it, shows them all. The knob scrolls through the messages. General calls (CQ) are shown in green.

Each row shows the UTC time, the signal in dB, the tone in Hz and the message. With internet time, it decodes from the first full slot. Without an accurate time, it tries different starting points until it finds the slot, which can take a couple of minutes.

JT65 does not need the time: it looks for signals as they arrive. Each message lasts about 47 seconds and appears when it ends.

## Battery-backed clock

At startup, the radio looks for a DS3231, DS1307 or PCF8563 on the I2C bus (SDA 21, SCL 22). If there is one, it takes the time from it and corrects it with internet time. **Menu > Clock** shows whether it was found. You don't need one to use the radio.

## Test status

| Part | Tested on | On the real radio |
|---|---|---|
| Backup | Real ATS25 Ultra and emulator | Yes |
| Firmware installation | Emulator | Yes |
| Restoring the backup | Emulator | Yes |
| Screens and menus | Simulator, with thousands of random taps | Yes |
| HamOS 25 startup | ESP32 emulator | Yes |
| Live screen, screenshots and video | Firmware in the emulator, and web page with a simulated radio | Yes |
| Keeping settings across versions | Emulator, from 0.3.1 to 0.4 | Yes |
| Internet time | Compiled only | Yes |
| Connecting to a Wi-Fi network | Compiled only | Yes |
| Si4732 and mixer control | Simulated chip | Receives on 40 and 20 meters. The mixer, only on 2 meters and UHF (NFM), with a nearby handheld |
| CW, RTTY and Feld Hell decoders | Generated signals | CW and RTTY yes, in 0.8.1. Hell, yes |
| FT8 | 69 real recordings from ft8_lib: 991 messages, against 1048 for that library. They were also used to test decoding without knowing the time | Yes, in 0.8.1 |
| JT65 | One real HF recording from WSJT-X: 8 messages. Generated signals: 60 of 60 at −20 dB, 48 of 60 at −21 dB and no false messages in 200 minutes of noise. Callsigns with a prefix or suffix (`KP4/K1ABC`) are **unchecked** | **No** |
| FT4 | Generated signals and one real recording from WSJT-X: 5 messages | **No** |
| Battery-backed clock | Simulated chips | **No** |
| SSTV | 18 modes against PySSTV audio, with noise and off-frequency tuning. Robot 72 and Wraase SC2-60 are included but untested | **No** |
| Weather fax | Generated signal | **No** |
| Bluetooth, propagation, settings through the radio's own web page, LNA, battery | Compiled only | **No** |

## Tests

They are in `firmware/test`: interface (`ui_test.mjs` and `rules_test.cpp`), live screen (`live_test.cpp`), radio chip (`radio_test.cpp`), FT8 and FT4 (`ft8_test.cpp`), JT65 (`jt65_test.cpp`), actual audio rate (`pace_test.cpp`), battery-backed clock (`rtc_test.cpp`), text (`decoder_test.cpp`), images (`image_test.cpp`), SSTV (`sstv_make.py` and `sstv_test.cpp`) and propagation (`solar_test.cpp`).

## Building

- Firmware: with PlatformIO, run `pio run` inside `firmware`. The full image is written to `.pio/build/ats25-ultra/firmware.factory.bin`.
- Simulator: with Emscripten, run `firmware/sim/build.sh`.
- Simulator screenshots used in this file: `KEEP=1 firmware/sim/build.sh` and `node firmware/sim/capturas.mjs`.
- Web page: `npm install` and `npm run build` inside `web`.

To support another radio, copy `firmware/src/boards/ats25_ultra.h`, change the pins and add a section to `platformio.ini`.

## Publishing a release

1. Change `APP_VERSION` in `firmware/src/ui/ui.h`.
2. Add a section with that number at the top of `CHANGELOG.md`, for example `## 0.9`, and the same one in Spanish in `CHANGELOG.es.md`.
3. Push the changes to `main`.

GitHub tests, builds and publishes automatically: it creates the release with the `.bin` and the changes, and updates the web page. If the number has not changed, it builds to check that everything works and does not publish a new release.

The first time, you have to choose **GitHub Actions** under **Settings > Pages > Source** in the repository.

## License

GPL 3, in `LICENSE`. Third-party components keep their own licenses.

## Third-party components

- ft8_lib, by Kārlis Goba (tables, CRC and message packing for FT8 and FT4), MIT license.
- JT65 follows the protocol and prefix table of WSJT-X, by Joe Taylor (K1JT) and contributors, GPL 3 license. The Reed-Solomon correction uses Phil Karn's (KA9Q) method.
- LovyanGFX 1.2.7 (display and touch), FreeBSD and MIT licenses.
- Si5351Arduino, by Etherkit, GPL 3 license.
- SSB patch for the Si4732, by Vadim Afonkin. It is taken from the PU2CLR SI4735 library at build time and is not in this folder. It is not free software and its author does not want it used commercially: the compiled images include it, so do not sell them.
- Barlow and Barlow Semi Condensed (typefaces), OFL 1.1 license.
- `esptool-js` 0.8.0, by Espressif, Apache 2.0 license.
- `web/src/stubs`: helper programs from `esptool-legacy-flasher-stub` v1.11.1, by Espressif, GPL 2 or later license. Code: https://github.com/espressif/esptool-legacy-flasher-stub
