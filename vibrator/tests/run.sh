#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -f "$out/motor_test"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror Motor.cpp tests/motor_test.cpp \
    -Wl,--wrap=opendir,--wrap=ioctl,--wrap=write -o "$out/motor_test"
"$out/motor_test"
