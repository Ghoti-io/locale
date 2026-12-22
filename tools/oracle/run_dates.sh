#!/bin/sh
#
# Ask V8 and ICU for the default formats of the root locale, and write
# <dir>/questions.txt, <dir>/dates_{icu,lkt,vai}.txt, the versions that answered
# beside each as .version, and <dir>/merged.txt. Both run in the images
# containers/IMAGES pins; an engine or image that cannot be had is a failure.
#
# Usage: tools/oracle/run_dates.sh <dir> <instants per zone>
#
# SPDX-License-Identifier: LGPL-3.0-only
# Copyright (C) 2026 Corey Pennycuff

set -eu

root=$(cd "$(dirname "$0")/../.." && pwd)
dir=$(cd "${1:?usage: run_dates.sh <dir> <count>}" && pwd)
count=${2:?usage: run_dates.sh <dir> <count>}

engine=${GHOTI_CONTAINER_ENGINE:-}
if [ -z "$engine" ]; then
  if command -v podman >/dev/null 2>&1; then engine=podman; else engine=docker; fi
fi
pin() { awk -F'\t' -v n="$1" '$1 == n {print $2}' "$root/tools/oracle/containers/IMAGES"; }
icu=$(pin icu)
node=$(pin node)
if ! "$engine" image inspect "$icu" >/dev/null 2>&1; then
  printf 'building %s (ICU from source; this takes a while)\n' "$icu"
  "$engine" build -t "$icu" "$root/tools/oracle/containers/icu"
fi

in_image() { "$engine" run --rm --init -i --network=none -v "$dir:/work:z" -w /work "$@"; }

cp "$root/tools/oracle/v8_dates.js" "$root/tools/oracle/icu_dates.cpp" "$dir/"
in_image "$node" node v8_dates.js zones > "$dir/zones.txt"
in_image "$node" node v8_dates.js merged > "$dir/merged.txt"
python3 "$root/tools/oracle/date_questions.py" "$dir/zones.txt" "$count" \
  > "$dir/questions.txt"
for locale in lkt vai; do
  in_image "$node" node v8_dates.js "$locale" \
    < "$dir/questions.txt" > "$dir/dates_$locale.txt" \
    2> "$dir/dates_$locale.version"
done
in_image "$icu" sh -c 'g++ -std=c++20 -O1 -Wall -o /tmp/icu_dates icu_dates.cpp \
  -licui18n -licuuc && /tmp/icu_dates' \
  < "$dir/questions.txt" > "$dir/dates_icu.txt" \
  2> "$dir/dates_icu.version"
