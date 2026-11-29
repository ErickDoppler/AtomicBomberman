#!/bin/sh
# Translates the patched game (tools/build.py output with relocations) to C in build/x2c2:  tools/x2c/translate.sh
# The address range of the asm glue (section .text.hook) moves when the platform layer changes: it is read from the map.
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
PY=${PY:-python}
cd "$ROOT"
BM_RELOC=1 $PY tools/build.py
set -- $(grep -E '^ \.text\.hook ' build/link.map | head -n 1)
LO=$(printf '%x' "$2")
HI=$(printf '%x' "$(($2 + $3))")
SYMS=$(awk -v lo="$2" -v hi="$(printf '0x%08x' "$(($2 + $3))")" '$1 ~ /^0x/ && NF == 2 { a = "0x" substr($1, length($1) - 7); if (a >= lo && a < hi) print substr(a, 3) }' build/link.map | tr '\n' ' ')
echo "glue code at $LO-$HI"
DIS_LO=$LO DIS_HI=$HI $PY tools/disasm.py build/bm95_reloc.exe build/bm95_hooks.pkl $SYMS $LO | grep -E "^instructions"
$PY tools/disasm.py build/bm95_reloc.exe build/bm95_reloc.pkl 44bdcc | grep -E "^instructions"
$PY tools/x2c/x2c.py build/bm95_reloc.exe build/x2c2 --pkl build/bm95_reloc.pkl --pkl build/bm95_hooks.pkl --map build/link.map
