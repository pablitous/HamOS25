#!/bin/sh
# Arma simulador.html, un solo archivo. Necesita Emscripten (em++) y Node.
set -e
cd "$(dirname "$0")"
for f in ../src/dsp/ft8/*.c; do emcc -O2 -c "$f" -o "ft8_$(basename "$f" .c).o"; done
em++ -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter main.cpp ../src/ui/*.cpp ../src/radio/bands.cpp ../src/radio/stations.cpp ../src/radio/sim_radio.cpp ../src/dsp/*.cpp ft8_*.o -o sim.js \
  -sSINGLE_FILE -sMODULARIZE -sEXPORT_NAME=Sim -sENVIRONMENT=web,node -sEXPORTED_RUNTIME_METHODS=ccall,HEAPU8,UTF8ToString $SIM_FLAGS
node -e 'const f=require("fs");f.writeFileSync("../../simulador.html",f.readFileSync("page.html","utf8").replace("/*SIM*/",()=>f.readFileSync("sim.js","utf8").replace(/<\/script/g,"<\\/script")))'
rm ft8_*.o
[ -n "$KEEP" ] || rm sim.js
