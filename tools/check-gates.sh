#!/bin/sh
#
# SPDX-License-Identifier: LGPL-3.0-only
# Copyright (C) 2026 Corey Pennycuff
#
# Plant a defect where each gate looks and require that gate to fail, saying
# what it should. Each plant runs on a fresh scratch copy of the repository;
# the same targets are first run unplanted, so that a failure afterwards is the
# plant's doing.
#
# Usage: tools/check-gates.sh PREFIX=<prefix>   (the arguments go to make)

set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

fresh() {
  rm -rf "$work/copy"
  mkdir "$work/copy"
  (cd "$root" && tar --exclude=./build --exclude=./third_party \
    --exclude=./.git -cf - .) | (cd "$work/copy" && tar -xf -)
  ln -s "$root/third_party" "$work/copy/third_party"
}

run() {
  log=$work/log
  status=0
  make -C "$work/copy" --no-print-directory -j4 "$@" >"$log" 2>&1 || status=$?
}

# plant <name> <expected-output> <file> <python-replacement> -- <make args>
# The replacement is a Python expression over the file's text `s`; a plant
# that changes nothing is an error, not a pass.
plant() {
  name=$1 expected=$2 file=$3 expression=$4
  shift 4
  fresh
  python3 -c '
import sys
path, expression = sys.argv[1], sys.argv[2]
s = open(path, encoding="utf-8").read()
t = eval(expression)
if t == s:
    sys.exit("the plant changed nothing: " + path)
open(path, "w", encoding="utf-8").write(t)
' "$work/copy/$file" "$expression"
  run "$@"
  if [ "$status" -eq 0 ]; then
    echo "check-gates: $name: the gate passed with the defect in place" >&2
    exit 1
  fi
  if ! grep -q -- "$expected" "$work/log"; then
    echo "check-gates: $name: failed, but not for the planted reason:" >&2
    tail -20 "$work/log" >&2
    exit 1
  fi
  echo "check-gates: $name: fails"
  planted=$((planted + 1))
}

planted=0
fresh
run "$@" test
if [ "$status" -ne 0 ]; then
  echo "check-gates: make test fails with nothing planted" >&2
  tail -20 "$work/log" >&2
  exit 1
fi
echo "check-gates: unplanted: passes"

plant "edited table" "not what the generator emits" \
  src/data/gen/numbers_data.c 's + "\n"' "$@" check-cldr-tables
plant "wrong Unicode pin" "UNICODE_VERSION\|UCA\|Unicode" \
  tools/cldr/UNICODE_VERSION '"16.0.0\n"' "$@" check-cldr-tables
plant "wrong download digest" "digest\|sha512\|SHA-512" \
  tools/cldr/MANIFEST 's.replace("\tsha512\t", "\tsha512\t0", 1)' \
  "$@" check-cldr-tables
plant "unprefixed export" "missing the ghotiio_locale" \
  src/locale.c 's + "\nGLOC_API int planted_export(void);\nGLOC_API int planted_export(void) { return 1; }\n"' \
  "$@" check-symbols
plant "forbidden include" "check-edges" \
  examples/version.c 's.replace("#include <stdio.h>", "#include <ghoti.io/unicode/unicode.h>\n#include <stdio.h>")' \
  "$@" check-edges
plant "rule without a stamp" "check-stamps" \
  Makefile 's + "\n$(OBJ_DIR)/planted.o: src/locale.c\n\t$(CC) $(CFLAGS) -c $< -o $@\n"' \
  "$@" check-stamps
plant "search that misses" "FAILED\|Aborted" \
  src/data/tables.c 's.replace("size_t high = t->count;", "size_t high = t->count - 1;")' \
  "$@" test TEST_GATES=
# -j1, so that the table is written before the tests are built.
plant "changed collation weight" "FAILED" \
  tools/cldr/gen_collation.py 's.replace("for order in range(len(source.han)):", "for order in reversed(range(len(source.han))):")' \
  "$@" -j1 gen-cldr-tables test TEST_GATES=
plant "weekdays off by one" "FAILED" \
  src/data/date_names.c 's.replace("[index % 7]", "[index - 1]")' \
  "$@" test TEST_GATES=
plant "changed value" "FAILED" \
  src/data/gen/lists_data.c 's.replace("gloc_data_list_separator = {POOL + 32, 2}", "gloc_data_list_separator = {POOL + 32, 1}")' \
  "$@" test TEST_GATES=

# The oracle's comparison needs no container to be shown to fail: a difference
# it has no reason for, and a reason that nothing needs.
printf 'likely.en\ten_Latn_US\n' >"$work/ours"
printf 'likely.en\ten_Latn_GB\n' >"$work/theirs"
for other in theirs ours; do
  if python3 "$root/tools/oracle/compare.py" "$work/ours" "$work/$other" \
      >"$work/log"; then
    echo "check-gates: oracle comparison passed against $other" >&2
    exit 1
  fi
done
grep -q "1 unexplained\|stale" "$work/log"
echo "check-gates: oracle comparison: fails"

# The same for the collation comparison, with enough pairs to count.
awk 'BEGIN {
  for (i = 0; i < 700000; i++) print "3 0 1 0 0 0 0 -\t61\t62"
  print "4 1 1 0 0 0 0 -\tFFFE\t20 FFFE" }' >"$work/pairs"
awk 'BEGIN { for (i = 0; i < 700000; i++) print substr("<=>", i % 3 + 1, 1)
  print "<" }' >"$work/ours"
awk '{ print $1 $1 }' "$work/ours" | sed '$s/.*/>>/' >"$work/theirs"
python3 "$root/tools/oracle/compare_collation.py" "$work/pairs" "$work/ours" \
  "$work/theirs" >"$work/log" || {
  echo "check-gates: collation comparison fails with nothing planted" >&2
  exit 1
}
sed '9s/.*/<</' "$work/theirs" >"$work/differs"
sed '$s/.*/<</' "$work/theirs" >"$work/stale"
for other in differs stale; do
  if python3 "$root/tools/oracle/compare_collation.py" "$work/pairs" \
      "$work/ours" "$work/$other" >"$work/log"; then
    echo "check-gates: collation comparison passed against $other" >&2
    exit 1
  fi
done
echo "check-gates: collation comparison: fails"

# And for the dates: text that differs, an offset neither the merged zones nor
# the releases account for, and a run that compared nothing.
dates() {
  mkdir -p "$work/dates"
  printf 'UTC\t0\n' >"$work/dates/questions.txt"
  printf 'Europe/Oslo\n' >"$work/dates/merged.txt"
  for name in icu lkt vai; do
    printf '0\td\tt\tdt\n' >"$work/dates/dates_$name.txt"
    printf 'V: zones 2026a\n' >"$work/dates/dates_$name.version"
  done
  cat >"$work/dates/library" <<'EOF'
#!/bin/sh
if [ "${1:-}" = version ]; then echo "library: zones 2026a"; exit; fi
while read -r line; do printf '0\td\tt\tdt\n'; done
EOF
  chmod +x "$work/dates/library"
}
compare_dates() {
  python3 "$root/tools/oracle/compare_dates.py" "$work/dates" \
    "$work/dates/library" >"$work/log"
}
dates
compare_dates || {
  echo "check-gates: date comparison fails with nothing planted" >&2
  exit 1
}
for defect in text offset nothing; do
  dates
  case $defect in
    text) printf '0\td\tt\tother\n' >"$work/dates/dates_vai.txt" ;;
    offset) printf '60\td\tt\tdt\n' >"$work/dates/dates_lkt.txt" ;;
    nothing) : >"$work/dates/questions.txt" ;;
  esac
  if compare_dates; then
    echo "check-gates: date comparison passed with a defect in the $defect" >&2
    exit 1
  fi
done
echo "check-gates: date comparison: fails"

echo "check-gates: $((planted + 3)) gates seen to fail"
