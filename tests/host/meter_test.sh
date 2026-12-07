#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build and run the level meters' ballistics test (tests/host/meter_test.c). The same test on a copy of app/meter.h whose
# release is tied to the frame, and on one whose hold is short, must fail: or it would not see either.
#   tests/host/meter_test.sh
# shellcheck disable=SC2086
# (the flag list is meant to split)
set -eu
cd "$(dirname "$0")/../.."
CC="${CC:-cc}"
FLAGS="-O2 -ffp-contract=off -std=c99 -Wall -Wextra -Werror"
mkdir -p build/host build/host/meter_frame build/host/meter_hold
$CC $FLAGS -Iapp -o build/host/meter_test tests/host/meter_test.c
build/host/meter_test
mutant() {                                           # NAME FROM TO: the test against meter.h with FROM replaced by TO
    sed "s/$2/$3/" app/meter.h > "build/host/meter_$1/meter.h"
    if cmp -s app/meter.h "build/host/meter_$1/meter.h"; then
        echo "meter_test: the $1 mutant was not made ($2 not found)"
        exit 1
    fi
    $CC $FLAGS -Ibuild/host/meter_$1 -o build/host/meter_test_$1 tests/host/meter_test.c
    if build/host/meter_test_$1 > build/host/meter_test_$1.log 2>&1; then
        echo "meter_test: a meter with its $1 broken passed the test"
        exit 1
    fi
    echo "meter_test: a meter with its $1 broken fails it ($(grep -c FAIL build/host/meter_test_$1.log) checks)"
}
mutant frame 'return (ms \* rate \* MET_ONE + 500u) \/ 1000u;' 'return ms * 0u + rate * 4u;'
mutant hold '#define MET_HOLD_MS 1000u' '#define MET_HOLD_MS 300u'
