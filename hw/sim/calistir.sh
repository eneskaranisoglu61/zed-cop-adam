#!/usr/bin/env bash
# Devre <-> C modeli karsilastirmasi (verilator ve gcc gerekir):  ./calistir.sh [kosu sayisi]
set -e; K="$(cd "$(dirname "$0")/../.." && pwd)"; O="${TMPDIR:-/tmp}/ca_obj"; mkdir -p "$O"
for f in fizik_model fizik_tablo; do gcc -O3 -c "$K/sw/$f.c" -o "$O/$f.o"; done
verilator --cc --exe --build -O3 -Wno-fatal -Wno-WIDTH -Wno-UNUSED --top-module cop_adam -Mdir "$O" -CFLAGS "-O2 -I$K/sw" \
  "$K"/hw/rtl/cop_adam.v "$K"/hw/rtl/fizik_motoru.v "$K"/hw/sim/tb.cpp "$O"/fizik_model.o "$O"/fizik_tablo.o >"$O/build.log" 2>&1 || { tail -20 "$O/build.log"; exit 1; }
"$O/Vcop_adam" "$@"
