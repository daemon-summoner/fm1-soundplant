#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The first core's fixed cost of a render stretch on the host (tests/host/prep_bench.c): the instructions a call of
# synth_prepare, synth_order, synth_idle, synth_split_ready and synth_bus_join. SYNTH_C=path measures another synth.c.
set -eu
cd "$(dirname "$0")/../.."
PY="${PYTHON:-python3}"
mkdir -p build/gen build/host
[ -f build/gen/wavetables.bin ] || "$PY" tools/gen_wavetables.py build/gen/wavetables.bin
[ -f build/gen/samples.h ] || "$PY" tools/gen_samples.py build/gen/samples.h >/dev/null
"$PY" tools/gen_presets.py build/gen/presets.h
${CC:-cc} -O2 -ffp-contract=off -std=c99 -Wall -Wextra -Wdouble-promotion -Werror -DPLAT_HOST -Iapp/dsp -Ibase/include -Ibuild/gen \
    -o build/host/prep_bench tests/host/prep_bench.c ${SYNTH_C:-app/dsp/synth.c} app/dsp/efx.c app/dsp/drumline.c app/dsp/d909.c app/dsp/digisophie.c \
    app/dsp/sample.c app/dsp/bass303.c
build/host/prep_bench
