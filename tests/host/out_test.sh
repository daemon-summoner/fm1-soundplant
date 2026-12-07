#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build and run the output stage's test (tests/host/out_test.c). The same test on copies of app/out.h with one thing broken
# each (the finite check, the zeroing of a faulty block, the glide's rate, the jump to the knob, the settling onto it, the
# clip, the scope's left side, its carry over a block's edge, its place before the gain) must fail: or it would not see it.
#   tests/host/out_test.sh
# shellcheck disable=SC2086
# (the flag list is meant to split)
set -eu
cd "$(dirname "$0")/../.."
CC="${CC:-cc}"
FLAGS="-O2 -ffp-contract=off -std=c99 -Wall -Wextra -Wdouble-promotion -Werror -Ibase/include"
mkdir -p build/host
$CC $FLAGS -Iapp -o build/host/out_test tests/host/out_test.c -lm
build/host/out_test
mutant() {                                           # NAME FROM TO: the test against out.h with FROM replaced by TO
    mkdir -p "build/host/out_$1"
    sed "s/$2/$3/" app/out.h > "build/host/out_$1/out.h"
    if cmp -s app/out.h "build/host/out_$1/out.h"; then
        echo "out_test: the $1 mutant was not made ($2 not found)"
        exit 1
    fi
    $CC $FLAGS -Ibuild/host/out_$1 -o build/host/out_test_$1 tests/host/out_test.c -lm
    if build/host/out_test_$1 > build/host/out_test_$1.log 2>&1; then
        echo "out_test: an output stage with its $1 broken passed the test"
        exit 1
    fi
    echo "out_test: an output stage with its $1 broken fails it ($(grep -c FAIL build/host/out_test_$1.log) checks)"
}
mutant finite 'OUT_NONFINITE 0x7F800000u' 'OUT_NONFINITE 0x7F800001u'
mutant zeroing 'l\[i\] = 0.0f;' 'l[i] = l[i];'
mutant fault '\*fault = 1;' '*fault = 0;'
mutant glide 'OUT_GLIDE (0.6848164f' 'OUT_GLIDE (0.4f'
mutant jump 'end = o->vol + d \* (OUT_GLIDE \* (float)n);' 'end = o->vol + d;'
mutant ramp 'g += step;' 'g += step * 0.0f;'
mutant snap 'OUT_SNAP 1.52587891e-5f' 'OUT_SNAP 0.0f'
mutant clip 'if (pk \* top > OUT_CEIL)' 'if (pk * top > 1e30f)'
mutant scale 'OUT_FULL 4194303.0f' 'OUT_FULL 4194304.0f'
mutant scope-side 'acc += x + y;' 'acc += x;'
mutant scope-carry 'o->k += len;' 'o->k = len;'
mutant scope-gain 'acc += x + y;' 'acc += (x + y) * g * (1.0f \/ OUT_FULL);'
