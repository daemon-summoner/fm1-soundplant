#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The half-rate voices (tests/host/half_test.c): aliases, images, level and the rate's switches. The same test on a
# build with a broken interpolator coefficient must fail, or it would not see the interpolator.
#   tests/host/half_test.sh
# shellcheck disable=SC2086
# (the flag and source lists are meant to split)
set -e
cd "$(dirname "$0")/../.."
CC="${CC:-cc}"
PY="${PYTHON:-python3}"
mkdir -p build/gen build/host
[ -f build/gen/wavetables.bin ] || "$PY" tools/gen_wavetables.py build/gen/wavetables.bin
[ -f build/gen/samples.h ] || "$PY" tools/gen_samples.py build/gen/samples.h >/dev/null
"$PY" tools/gen_presets.py build/gen/presets.h
[ -f build/gen/breaks.bin ] || "$PY" tools/soundplant_samples.py build --no-factory build/gen/breaks.bin breaks >/dev/null
SRC="app/dsp/synth.c app/dsp/efx.c app/dsp/drumline.c app/dsp/d909.c app/dsp/digisophie.c app/dsp/sample.c"
FLAGS="-O2 -ffp-contract=off -std=c99 -Wall -Wextra -Wdouble-promotion -Werror -DPLAT_HOST -Iapp/dsp -Ibase/include -Ibuild/gen"
$CC $FLAGS -o build/host/half_test tests/host/half_test.c $SRC -lm
build/host/half_test
sed 's/^#define HB_A1 0\.574556f/#define HB_A1 0.3f/' app/dsp/synth.c > build/host/half_broken_synth.c
if cmp -s app/dsp/synth.c build/host/half_broken_synth.c; then
    echo "half_test: the broken-interpolator build was not made (HB_A1 not found)"
    exit 1
fi
$CC $FLAGS -o build/host/half_test_broken tests/host/half_test.c build/host/half_broken_synth.c ${SRC#app/dsp/synth.c} -lm
if build/host/half_test_broken > build/host/half_test_broken.log 2>&1; then
    echo "half_test: a broken interpolator passed the test"
    exit 1
fi
echo "half_test: a broken interpolator fails it ($(grep -c FAIL build/host/half_test_broken.log) checks)"
