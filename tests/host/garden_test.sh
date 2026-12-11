#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build and run the SoundPlant Band RPG state tests (tests/host/garden_test.c).
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build/host
${CC:-cc} -O2 -ffp-contract=off -std=gnu99 -Wall -Wextra -Wno-unused-function -Werror \
    -Iapp -o build/host/garden_test tests/host/garden_test.c
build/host/garden_test
