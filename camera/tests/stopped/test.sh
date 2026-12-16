#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
set -eu
base=$(CDPATH='' cd "$(dirname "$0")" && pwd)
src=${1:-"$base/../.."}
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
sed -n '/^std::unique_ptr<V4L2Frame> ExternalCameraDeviceSession::dequeueV4l2FrameLocked/,/^bool ExternalCameraDeviceSession::isSupported(/{ /^bool ExternalCameraDeviceSession::isSupported(/!p; }' "$src/ExternalCameraDeviceSession.cpp" >"$dir/queue.inc"
cp "$base/test.cpp" "$dir/"
g++ -I"$src" -std=c++17 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -no-pie -g "$dir/test.cpp" -o "$dir/test"
timeout 15 "$dir/test"
