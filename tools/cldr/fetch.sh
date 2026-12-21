#!/bin/sh
#
# Fetch the CLDR release every table in src/data/gen is generated from.
#
# The release is not committed: it is large, it is reproducible from a version
# number and a URL, and committing it would make this repository a second copy
# of somebody else's data. The tables generated from it are committed, so a
# build needs neither the network nor Python. Only check-tables, which
# regenerates them and compares, needs what this script fetches.
#
# Everything lands in third_party/cldr/<release>/, which .gitignore excludes.
# Each file is checked against the digest in tools/cldr/MANIFEST, and a file
# already there with that digest is not fetched again.
#
# Usage:  tools/cldr/fetch.sh
#
# SPDX-License-Identifier: LGPL-3.0-only
# Copyright (C) 2026 Corey Pennycuff

set -eu

root=$(cd "$(dirname "$0")/../.." && pwd)
release=$(cat "$root/tools/cldr/CLDR_RELEASE")
dest="$root/third_party/cldr/$release"
mkdir -p "$dest"

tab=$(printf '\t')
grep -v '^#' "$root/tools/cldr/MANIFEST" | while IFS="$tab" read -r name algo digest url; do
  [ -n "$name" ] || continue
  if [ -s "$dest/$name" ] \
      && [ "$("${algo}sum" "$dest/$name" | cut -d' ' -f1)" = "$digest" ]; then
    printf 'have    %s\n' "$name"
    continue
  fi
  printf 'fetch   %s\n' "$url"
  curl --fail --silent --show-error --location --output "$dest/$name.part" "$url"
  got=$("${algo}sum" "$dest/$name.part" | cut -d' ' -f1)
  if [ "$got" != "$digest" ]; then
    rm -f "$dest/$name.part"
    printf 'fetch.sh: %s does not match the %s digest in tools/cldr/MANIFEST\n' \
      "$name" "$algo" >&2
    exit 1
  fi
  mv "$dest/$name.part" "$dest/$name"
done
printf 'done    %s\n' "$dest"
