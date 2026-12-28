# ATS25 Ultra: data from this radio

**English** · [Español](radio.es.md)

Transcription of the nine H-RADIO information screens, photographed on December 27, 2026. The pins are detailed in [pines.md](pines.md).

The license key appears in one of the photos and was left out here on purpose.

## Device info

| Item | Value |
|---|---|
| Manufacturer | BULOTI |
| Model | ATS25Ultra |
| Components | SI5351/SA612, SI4732A10, ESP32 WROOM32U, TFT ILI9488 IPS, KCX BT TX/RX |
| Manufacturing date | 11.2025 |
| Serial number | it is the MAC of the ESP32 (not published) |

## Circuit elements

| Element | GPIO or address |
|---|---|
| I2C SDA/SCL | 21/22 |
| SI473x reset | 12 |
| Knob A/B/push button | 17/16/33 |
| Battery: measurement/charging | 35/36 |
| Hardware mute | none |
| Beeper | 13 |
| Display brightness | 14 |
| CW and digital decoder | 39 |
| Audio spectrum | 32 |
| Buttons | none |
| LNA | 26 |
| High-impedance antenna input | none |
| Bluetooth | 27, RX 25 |
| SI473x | 0x63 |
| SI5351 | 0x60 |
| PCF857x | OFF |
| RF filters | GPO: not used |
| RF mixer | GPO 2 |

## ESP32

| Item | Value |
|---|---|
| Model | ESP32-D0WDQ5, revision 1, 2 cores |
| SDK | v3.3.5-1-g85c43024c |
| Crystal | 40 MHz |
| CPU | 240 MHz |
| Peripheral clock | 80000000 Hz |
| Temperature | 47 °C |
| Free / minimum memory | 84924 / 27552 bytes |
| EEPROM used / free | 232 / 48 bytes |

## ESP32 firmware

| Item | Value |
|---|---|
| Version | 4.21 AIR beta |
| Built | 27.10.2025 |
| Display | ILI9488I IPS, 480x320 px |
| Time zone | UTC-03:00 |
| Battery | 3.77 V, 100% |
| Wi-Fi | on, disconnected |
| Access point | H-RADIO, password harduino, off |

The date, time, SSID, RSSI and web clients were empty.

## Radio chip (SI473x firmware)

| Item | Value on screen | Meaning |
|---|---|---|
| Part Number (HEX) | 20 | 0x20 = 32, that is, Si4732 |
| Firmware Major / Minor | 49 / 48 | ASCII codes for "1" and "0": 1.0 |
| Patch ID | 00 | |
| Component Major / Minor | 54 / 48 | ASCII codes for "6" and "0": 6.0 |
| Chip Revision | 65 | ASCII code for "A" |

## State when the photo was taken (SI473x)

| Item | Value |
|---|---|
| Frequency, band and mode | 14163.00 kHz, 20M, USB |
| Tuning step | 1 kHz |
| Steps by mode | MW 9, AM 1, SSB 1, FM 200 kHz |
| Bandwidth | 2200 Hz |
| Bandwidths by mode | SSB 2200, SYNC 4000, AM 4000, FM AUTO |
| BFO | OFF, 6000 Hz, step 25 Hz |
| SI5351 frequency | 32768.00 Hz |
| RSSI / SNR | 7 dBuV / 0 dB |
| Stereo | OFF |
| Volume | 42 |
| Squelch (SQL) | 0 dB |
| AGC | ON, ATT 28 |
| LNA gain index | 0/28 |
| Maximum AVC gain | 36 |
| Antenna capacitor | 1 |

## Bands list

| No. | Band | Mode | From | To | Unit |
|---|---|---|---|---|---|
| 1 | FM | FM | 87.90 | 107.90 | MHz |
| 2 | LW | AM | 153 | 279 | kHz |
| 3 | MW | AM | 530 | 1700 | kHz |
| 4 | NDB | AM | 280 | 470 | kHz |
| 5 | 630M | LSB | 472 | 479 | kHz |
| 6 | 160M | LSB | 1800 | 2000 | kHz |
| 7 | 120M | AM | 2300 | 2495 | kHz |
| 8 | 90M | AM | 3200 | 3400 | kHz |
| 9 | 80M | LSB | 3500 | 4000 | kHz |
| 10 | 75M | AM | 3900 | 4000 | kHz |
| 11 | 60M | AM | 4750 | 5060 | kHz |
| 12 | 60M | LSB | 5250 | 5450 | kHz |
| 13 | 49M | AM | 5900 | 6200 | kHz |
| 14 | 40M | LSB | 7000 | 7300 | kHz |
| 15 | 41M | AM | 7200 | 7600 | kHz |
| 16 | 31M | AM | 9400 | 9900 | kHz |
| 17 | 30M | USB | 10100 | 10150 | kHz |
| 18 | 25M | AM | 11600 | 12200 | kHz |
| 19 | 22M | AM | 13570 | 13870 | kHz |
| 20 | 20M | USB | 14000 | 14350 | kHz |
| 21 | 19M | AM | 15100 | 15800 | kHz |
| 22 | 16M | AM | 17480 | 17900 | kHz |
| 23 | 17M | USB | 18068 | 18168 | kHz |
| 24 | 15M | AM | 18900 | 19020 | kHz |
| 25 | 15M | USB | 21000 | 21450 | kHz |
| 26 | 13M | AM | 21450 | 21850 | kHz |
| 27 | 12M | USB | 24890 | 24990 | kHz |
| 28 | 11M | AM | 25600 | 26100 | kHz |
| 29 | CB | AM | 26105 | 27985 | kHz |
| 30 | 10M | USB | 28000 | 29700 | kHz |
| 31 | HF | AM | 149 | 30000 | kHz |
| 32 | 6M | USB | 50000 | 54000 | kHz |
| 33 | AIR | AM | 118000 | 137000 | kHz |
| 34 | 2M | FM | 144000 | 148000 | kHz |
| 35 | MAR | FM | 156000 | 174000 | kHz |
| 36 | VHF | AM | 30000 | 280000 | kHz |

## Credits shown by H-RADIO (Developers)

Bernard Binns, Ricardo Lima Caratti (PU2CLR), Gert Baak (PE0MGB), Dimi @dsiberia9s (A-Explorer), Vadim Afonkin (Patch SSB), Dave Zantow (N9EWO), Antonino Russo (IU4ALH), Alexey Krupachev (RA3IAI), Alexandru Puiu (YO2LDK), Ulrich Schmidt (SSTV ideas). All rights reserved, @ 2025 HARDUINO, http://harduino.ru.
