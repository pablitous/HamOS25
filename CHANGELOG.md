# Changes

**English** · [Español](CHANGELOG.es.md)

## 0.8.5

- New **UHF** band, from 400 to 470 MHz in NFM, with 12.5 kHz steps. It is less sensitive than the other bands, and strong signals from around 120 and 160 MHz may slip in.
- The marine band (**MAR**) starts on channel 16, 156.800 MHz, and the knob moves one channel at a time, in 25 kHz steps.
- On 2 meters, marine and UHF the frequency shows three decimals: 156.825 used to appear as 156.82.
- Settings, memories and band changes are kept when updating. Going back to an earlier version erases the band changes and the last frequencies.

## 0.8.4

- Fixes FM reception on 2 meters and marine: the signal came in but the voice was almost silent. It is now received as narrow FM and the screen shows **NFM**. It works on any FM frequency outside 64 to 108 MHz with the filter on AUTO; choosing another filter goes back to wide FM.
- In NFM the S meter reads lower than before, because it measures to one side of the signal.
- The tuning step shows its decimals: 12.5 kHz used to appear as 12.

## 0.8.3

- English is now the main language. A new radio, or one whose settings are erased, starts in English. When updating, each radio stays in the language it had. Change it in **Menu > Language**.
- The page the radio serves over Wi-Fi is in English and Spanish, following the language chosen on the radio.
- The web page and the simulator are in English and Spanish, with a button to switch.

## 0.8.2

- The audio waterfall moves with the knob in LSB, USB and CW: each signal stays in place while tuning.
- The audio waterfall and the band sweep adjust to the background noise. Before, with a lot of noise, everything was one color and signals could not be told apart.
- Fixes the band sweep: after tapping Sweep it stayed stuck on the first point.
- The sweep waits for the chip to finish tuning each point before measuring.
- Fixes some bright dots that always appeared at the right edge of the audio waterfall.
- The band sweep explains how to start when it is still empty.

## 0.8.1

- Fixes the restart when switching to SSTV and the low memory warning with Wi-Fi off. The picture takes up less memory and there is always some free.
- The battery is measured with the ESP32 calibration. Before, it read almost half a volt low.
- Battery percentage on the main screen. Tap it to switch to voltage; tap the time to open the clock.
- In the decoders, holding the mode button opens the list to choose any of them. In FT8, FT4 and JT65, holding **Next band** shows all the bands.
- With the volume at zero or muted, the AGC stays still so that its noise is not heard.

## 0.8

- The firmware is now called HamOS 25. Settings and memories are kept when updating.
- The startup screen shows the address of the project on GitHub.
- The web page can install the latest version with one button.

## 0.7.4

- FT8, FT4, JT65, CW, RTTY and the pictures take the audio from the input that arrives clean. Before, it arrived saturated or empty.
- The FT8 screen warns if the volume is too low or too high to decode.

## 0.7.3

- Fixes an endless restart at startup with automatic time turned off. Earlier versions that already had that setting have the bug.

## 0.7.2

- Records the audio the radio receives over USB, to study faults.

## 0.7.1

- Measures the actual audio rate and corrects it for the decoders.

## 0.7

- JT65.

## 0.6

- FT8 and FT4.
- Battery-backed clock: DS3231, DS1307 and PCF8563.
- When you return to a band, that band's mode is used.
