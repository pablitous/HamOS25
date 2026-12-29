# ATS25 Ultra pin map

**English** · [Español](pines.es.md)

It comes from reading the H-RADIO 4.21 AIR beta program in the backup of this radio (December 27, 2026). The backup has model 10 stored, which is "ATS25Ultra" in the program's list.

The radio's "Circuit elements" screen later confirmed all the pins for I2C, knob, battery, beeper, backlight, LNA, Bluetooth, decoder and spectrum. The display and touch pins are not shown there and come only from the program. The rest of the data is in [radio.md](radio.md).

Nothing was measured on the board. "High" means that the program uses that pin directly and unambiguously. "Medium" means that the pin is clear, but what it does or how it is activated is still to be confirmed.

## Display and touch (shared SPI bus)

| Signal | GPIO | Confidence |
|---|---|---|
| SCLK | 18 | High |
| MISO | 19 | High |
| MOSI | 23 | High |
| CS of the ILI9488 display | 15 | High |
| DC | 2 | High |
| Display RESET | 4 | High |
| Touch CS (XPT2046-type commands) | 5 | High |
| Backlight | 14 | High |

## Radio (I2C bus)

| Signal | GPIO or address | Confidence |
|---|---|---|
| SDA | 21 | High |
| SCL | 22 | High |
| Si4732 RESET | 12 | High |
| Si4732 | 0x63 | High |
| Si5351 | 0x60, 25 MHz crystal | High |
| 32.768 kHz clock for the Si4732 | CLK1 output of the Si5351 | Medium |

## Knob

| Signal | GPIO | Confidence |
|---|---|---|
| A | 17 | High |
| B | 16 | High |
| Push button | 33 | High |

## Other

| Signal | GPIO | Confidence |
|---|---|---|
| Battery measurement | 35 | High |
| Charging status | 36 | High |
| Beeper | 13 | High |
| Antenna amplifier (LNA) enable, high level | 26 | High |
| Bluetooth, module power (high level) | 27 | High |
| Bluetooth, speaker mode (high level, together with 27) | 25 | High |
| CW and digital decoder | 39 | High |
| Audio spectrum | 32 | High |

This model has no audio mute pin, high-impedance antenna pin or power pin.

## How each band is received

This comes from the same reading of the program. It describes how it works; it is not code.

| What | How |
|---|---|
| CLK1 of the Si5351 | 32.768 kHz clock of the Si4732 |
| CLK0 of the Si5351 | Oscillator of the mixer (SA612) |
| GPO 1 of the Si4732 | 1 in AM and SSB, 0 in FM |
| GPO 2 of the Si4732 | 1 when the mixer is used |
| Mixer is used | In AM and SSB above 30 MHz, and in FM outside 64 to 108 MHz |
| Oscillator | Wanted frequency minus the intermediate frequency |
| Intermediate frequency in AM and SSB | Between 12.3 and 30 MHz, wherever there is less noise |
| Intermediate frequency in wide FM | Between 75 and 86 MHz |

Narrow FM on 2 meters and marine (shown as NFM) is received with the chip in AM mode, with the 6 kHz filter and tuned 8 kHz off the station. At the edge of the filter, changes in frequency become changes in amplitude, which the chip then demodulates. In normal FM mode the chip expects the 75 kHz deviation of a broadcast station, so a handheld, which uses 2.5 to 5 kHz, is almost silent. This was measured on the radio on December 29, 2026.

HamOS 25 does the same at 9 kHz, which gave the clearest voice in that test. Other H-RADIO models have a second mixer for NFM; in this one that option is stored as disabled.

The UHF band (400 to 470 MHz) is an addition of HamOS 25. When the mixer needs more than 220 MHz, the Si5351 is set to a third of that frequency and its third harmonic does the mixing: for 435 MHz, 138.6 MHz. The fundamental mixes too, so signals 19.25 MHz above and below it can also be heard.

The Bluetooth module (KCX) works on its own: no data line to the ESP32 is known, so HamOS 25 can only turn it on and choose the mode.

## Still to be confirmed

- The battery voltage divider. HamOS 25 assumes 2.

## Measured on the radio

Recorded over USB on December 27, 2026, on 7.074 MHz USB, looking at both audio pins at once. RMS level in converter steps (the limit is 2048).

| Volume | Pin 32 | Pin 39 |
|---|---|---|
| 5 | 142 (only its own noise) | 6 (nothing) |
| 30 | 152 | 5 (nothing) |
| 42 | 264, clean | 1370, clipped 41% of the time |
| 63 | 1571, clipped 43% of the time | 1292, clipped |

That is why all the decoders use pin 32, with the volume between 42 and 50.

The speaker and pin 32 share the same chip output. On December 28, 2026, muting only the left or only the right channel of the Si4732 (property `0x4001`) was tried: in both cases everything goes silent and FT8 stops receiving. That is why the speaker cannot be cut while decoding.

Turning the volume down is possible, but messages are lost. In a calculation with noise recorded from this radio and real FT8 signals added, out of every 100 messages decoded at volume 46, about 90 remain at 38, 70 at 34 and 50 at 30.
