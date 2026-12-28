#!/bin/sh
# run.sh [SEEDS [PASSES]]: the rules beside the original's code, one run for each seed, 4 at a time.
# It needs a C compiler, Python 3 and the original in original/.
root=$(cd "$(dirname "$0")/../.." && pwd); out=$root/build/test/rules
mkdir -p "$out" && python3 "$root/tools/map/memory.py" "$out/memory.bin" || exit 2
cc -O2 -Wall -Wextra -Wno-unused-function -Wno-sign-compare -DHOST -o "$out/compare" "$root/test/rules/compare.c" "$root/src/rules/rules.c" "$root/src/rules/state.c" || exit 2
seq 1 "${1:-12}" | xargs -P 4 -I N sh -c '"$0" "$1" N "$2" || exit 255' "$out/compare" "$out/memory.bin" "${2:-20000}"
