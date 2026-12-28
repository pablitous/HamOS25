#!/bin/sh
# Compila y corre en la computadora las pruebas que no necesitan grabaciones.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
for f in src/dsp/ft8/*.c; do cc -O1 -c "$f" -o "$out/$(basename "$f" .c).o"; done
c="c++ -std=c++17 -O1"
$c test/rules_test.cpp src/ui/*.cpp src/dsp/*.cpp src/radio/bands.cpp src/radio/stations.cpp src/radio/sim_radio.cpp "$out"/*.o -o "$out/rules"
$c test/radio_test.cpp src/radio/si473x.cpp src/radio/chip_radio.cpp src/radio/bands.cpp -o "$out/radio"
$c test/decoder_test.cpp src/dsp/decoder.cpp -o "$out/decoder"
$c test/rtc_test.cpp -o "$out/rtc"
"$out/rules" "$out"
"$out/radio"
"$out/decoder"
"$out/rtc"
rm -r "$out"
echo "Todas las pruebas pasaron"
