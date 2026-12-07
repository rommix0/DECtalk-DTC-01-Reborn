#!/bin/sh
# The WebAssembly build: dectalk.js + dectalk.wasm next to index.html in build/web. Needs Emscripten (emcc on PATH:
# source emsdk_env.sh first). The kernel's tasks are Emscripten fibers, hence Asyncify (src/kernel/kernel.c).
set -e
cd "$(dirname "$0")/../.."
S=src/speech
mkdir -p build/web
emcc -O2 -std=c99 -o build/web/dectalk.js \
  src/web/web.c $S/engine.c \
  $S/tx_scan.c $S/tx_num.c $S/tx_word.c $S/tx_dict.c $S/tx_lts.c $S/tx_phon.c $S/tx_clause.c \
  $S/tx_rom.c $S/tx_rom_lts.c $S/tx_rom_dict.c \
  $S/ph_frame.c $S/ph_timing.c $S/ph_alloph.c $S/ph_clause.c $S/ph_command.c $S/ph_task.c $S/ph_rom.c \
  $S/dsp_synth.c $S/dsp_rom.c $S/dsp_link.c \
  src/kernel/kernel.c src/kernel/console.c \
  -sASYNCIFY -sALLOW_MEMORY_GROWTH -sMODULARIZE -sEXPORT_ES6 -sEXPORT_NAME=createDectalk -sENVIRONMENT=web \
  -sEXPORTED_FUNCTIONS=_malloc,_free -sEXPORTED_RUNTIME_METHODS=ccall,stringToNewUTF8,UTF8ToString,HEAP16
cp src/web/index.html build/web/
