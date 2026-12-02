#!/usr/bin/env bash
# Build the 12x12 Frisian engine (scan72) to WebAssembly, single-threaded.
# Needs emcc on PATH and the net at ../data/eval_frisian12.net (not in git; regenerate with tools/transfer_net.py).
# Output: $OUT (default ../../web12): engine.js, engine.wasm, engine.data
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="$HERE/../src"
OUT="${OUT:-$HERE/../../web12}"
mkdir -p "$OUT"
SOURCES=$(ls "$SRC"/*.cpp | grep -v -E '/(main|dxp|socket|bb_base|bb_comp|bb_index|book)\.cpp$')
em++ -std=c++14 -O2 -fno-rtti -fexceptions -DNDEBUG -w \
  $SOURCES "$HERE/api.cpp" -I"$SRC" \
  -sMODULARIZE=1 -sEXPORT_NAME=createEngine -sENVIRONMENT=web,worker \
  -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=8388608 -sINITIAL_MEMORY=134217728 \
  -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,UTF8ToString \
  -sEXPORTED_FUNCTIONS=_analyze,_analyze_nobook,_analyze_fen,_set_depth,_geometry,_malloc,_free \
  --preload-file "$HERE/../data/eval_frisian12.net@/data/eval_frisian12.net" \
  -o "$OUT/engine.js"
echo "built $OUT/engine.js"
