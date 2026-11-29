#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build/host
${CC:-cc} -O2 -Wall -Wextra -Werror -Wdouble-promotion \
    -DPLAT_HOST -Iapp -Iapp/seq -Iapp/dsp -Ibase/include -Ibuild/gen \
    tests/host/chord_glitch_test.c app/seq/seq.c app/seq/pattern.c \
    -o build/host/chord_glitch_test -lm
./build/host/chord_glitch_test
