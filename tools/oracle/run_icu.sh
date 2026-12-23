#!/bin/sh
#
# Compile icu_root.cpp and icu_collate.cpp inside the pinned ICU image and ask
# them the questions in <dir>/library.txt and <dir>/pairs.txt, writing the
# answers to <dir>/icu.txt and <dir>/icu_order.txt.
#
# Usage: tools/oracle/run_icu.sh <dir> [zones]
#
# With "zones" it writes <dir>/icu_zones.txt instead: every time zone and link
# ICU knows, which gloc_dump then asks the library to name.
#
# The container engine is $GHOTI_CONTAINER_ENGINE, or podman, or docker. An
# engine or image that cannot be had is a failure, never a skip.
#
# SPDX-License-Identifier: LGPL-3.0-only
# Copyright (C) 2026 Corey Pennycuff

set -eu

root=$(cd "$(dirname "$0")/../.." && pwd)
dir=$(cd "${1:?usage: run_icu.sh <dir> [zones]}" && pwd)

engine=${GHOTI_CONTAINER_ENGINE:-}
if [ -z "$engine" ]; then
  if command -v podman >/dev/null 2>&1; then engine=podman; else engine=docker; fi
fi
image=$(awk -F'\t' '$1 == "icu" {print $2}' "$root/tools/oracle/containers/IMAGES")

if ! "$engine" image inspect "$image" >/dev/null 2>&1; then
  printf 'building %s (ICU from source; this takes a while)\n' "$image"
  "$engine" build -t "$image" "$root/tools/oracle/containers/icu"
fi

cp "$root/tools/oracle/icu_root.cpp" "$root/tools/oracle/icu_collate.cpp" "$dir/"
if [ "${2:-}" = zones ]; then
  "$engine" run --rm --init --network=none -v "$dir:/work:z" -w /work "$image" \
    sh -c 'g++ -std=c++20 -O1 -Wall -o /tmp/icu_root icu_root.cpp -licui18n -licuuc \
      && /tmp/icu_root zones > icu_zones.txt'
  exit
fi

"$engine" run --rm --init --network=none -v "$dir:/work:z" -w /work "$image" \
  sh -c 'g++ -std=c++20 -O1 -Wall -o /tmp/icu_root icu_root.cpp -licui18n -licuuc \
    && /tmp/icu_root library.txt > icu.txt \
    && g++ -std=c++20 -O1 -Wall -o /tmp/icu_collate icu_collate.cpp -licui18n -licuuc \
    && /tmp/icu_collate pairs.txt > icu_order.txt'
