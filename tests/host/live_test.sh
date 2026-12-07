#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The sample slices under live edits (live_test.c, under ASan and UBSan) and, where no track has points of its own, against
# what the even slices played at 5dba138 (live_base.c, tests/fixtures/slices_5dba138.txt).
#   tests/host/live_test.sh
#   tests/host/live_test.sh base DIR      the fixture made again, from that commit: git archive 5dba138 tools app/dsp
#                                         app/samples | tar -x -C DIR
set -e
cd "$(dirname "$0")/../.."
CC="${CC:-cc}"
PY="${PYTHON:-python3}"
mkdir -p build/gen build/host
"$PY" tools/gen_wavetables.py build/gen/wavetables.h
"$PY" tools/gen_presets.py build/gen/presets.h
[ -f build/gen/samples.h ] || "$PY" tools/gen_samples.py build/gen/samples.h >/dev/null
[ -f build/gen/breaks.bin ] || "$PY" tools/soundplant_samples.py build --no-factory build/gen/breaks.bin breaks >/dev/null
build() {                                        # OUT TEST DSP GEN FLAGS..
    out="$1"; src="$2"; D="$3"; G="$4"; shift 4
    $CC -ffp-contract=off -std=c99 -Wall -Wextra -Wno-unused-function -DPLAT_HOST "$@" -I"$D" -Ibase/include -I"$G" \
        -Itests/host -o "build/host/$out" "tests/host/$src" "$D/synth.c" "$D/efx.c" "$D/drumline.c" "$D/d909.c" \
        "$D/digisophie.c" "$D/sample.c" "$D/bass303.c" -lm
}
if [ "${1:-}" = base ]; then
    B="$2"
    mkdir -p "$B/build/gen"
    "$PY" "$B/tools/gen_wavetables.py" "$B/build/gen/wavetables.h"
    "$PY" "$B/tools/gen_presets.py" "$B/build/gen/presets.h"
    "$PY" "$B/tools/gen_samples.py" "$B/build/gen/samples.h" >/dev/null
    build live_base_old live_base.c "$B/app/dsp" "$B/build/gen" -O2 -DBASE
    build/host/live_base_old > tests/fixtures/slices_5dba138.txt
    wc -l tests/fixtures/slices_5dba138.txt
    exit 0
fi
build live_test live_test.c app/dsp build/gen -O2 -g -Werror -fsanitize=address,undefined -fno-sanitize=shift-base \
    -fno-sanitize-recover=undefined              # (shift-base: base's fm_exp2f, as cuts_stress.sh)
build/host/live_test
build live_base live_base.c app/dsp build/gen -O2 -Werror
build/host/live_base > build/host/live_base.txt
if cmp -s tests/fixtures/slices_5dba138.txt build/host/live_base.txt; then
    echo "even slices, no points of a track's own: $(wc -l < build/host/live_base.txt) fingerprints, all as at 5dba138"
else
    echo "FAIL even slices, no points of a track's own, against 5dba138:"
    diff tests/fixtures/slices_5dba138.txt build/host/live_base.txt | grep '^>' | head -20
    exit 1
fi
