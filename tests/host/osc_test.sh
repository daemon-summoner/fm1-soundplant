#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The analog oscillator's fast path (tests/host/osc_test.c) against the plain formula. The same test on a build whose
# wrap test is too narrow must fail, or it would not see the guard.
#   tests/host/osc_test.sh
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
SRC="app/dsp/efx.c app/dsp/drumline.c app/dsp/d909.c app/dsp/digisophie.c app/dsp/sample.c"
FLAGS="-O2 -ffp-contract=off -std=gnu99 -Wall -Wextra -Wdouble-promotion -Werror -DPLAT_HOST -Iapp/dsp -Ibase/include -Ibuild/gen"
$CC $FLAGS -o build/host/osc_test tests/host/osc_test.c $SRC -lm
build/host/osc_test
sed 's/return t < dt || t > 1\.0f - dt;/return t < 0.5f * dt || t > 1.0f - 0.5f * dt;/' app/dsp/synth.c >build/host/osc_broken_synth.c
if cmp -s app/dsp/synth.c build/host/osc_broken_synth.c; then
	echo "osc_test: the narrow-guard build was not made (near_wrap not found)"
	exit 1
fi
sed 's#"../../app/dsp/synth.c"#"osc_broken_synth.c"#' tests/host/osc_test.c >build/host/osc_test_broken.c
$CC $FLAGS -Itests/host -Ibuild/host -o build/host/osc_test_broken build/host/osc_test_broken.c $SRC -lm
if build/host/osc_test_broken >build/host/osc_test_broken.log 2>&1; then
	echo "osc_test: a narrow wrap test passed the test"
	exit 1
fi
echo "osc_test: a narrow wrap test fails it ($(grep -c FAIL build/host/osc_test_broken.log) checks)"
