#!/bin/sh
#
# Compile icu_root.cpp inside the pinned ICU image and ask it the questions in
# <dir>/library.txt, writing its answers to <dir>/icu.txt.
#
# Usage: tools/oracle/run_icu.sh <dir>
#
# The container engine is $GHOTI_CONTAINER_ENGINE, or podman, or docker. An
# engine or image that cannot be had is a failure, never a skip.
#
# SPDX-License-Identifier: LGPL-3.0-only
# Copyright (C) 2026 Corey Pennycuff

set -eu

root=$(cd "$(dirname "$0")/../.." && pwd)
dir=$(cd "${1:?usage: run_icu.sh <dir>}" && pwd)

engine=${GHOTI_CONTAINER_ENGINE:-}
if [ -z "$engine" ]; then
  if command -v podman >/dev/null 2>&1; then engine=podman; else engine=docker; fi
fi
image=$(awk -F'\t' '$1 == "icu" {print $2}' "$root/tools/oracle/containers/IMAGES")

if ! "$engine" image inspect "$image" >/dev/null 2>&1; then
  printf 'building %s (ICU from source; this takes a while)\n' "$image"
  "$engine" build -t "$image" "$root/tools/oracle/containers/icu"
fi

cp "$root/tools/oracle/icu_root.cpp" "$dir/icu_root.cpp"
"$engine" run --rm --init --network=none -v "$dir:/work:z" -w /work "$image" \
  sh -c 'g++ -std=c++20 -O1 -Wall -o /tmp/icu_root icu_root.cpp -licui18n -licuuc \
    && /tmp/icu_root library.txt > icu.txt'
