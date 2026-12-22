# Ghoti.io Locale

Locale data from the Unicode Common Locale Data Repository (CLDR), for the
Ghoti.io C libraries: one release, pinned, compiled into the library, and read
without files, environment or the C locale. The prefix is `GLOC`. It is part of
the [Ghoti.io suite](https://github.com/Ghoti-io/suite).

The algorithms stay in the libraries whose domain they are (collation in
[unicode](https://github.com/Ghoti-io/unicode), number formatting in
[math](https://github.com/Ghoti-io/math), date formatting in
[chron](https://github.com/Ghoti-io/chron)). Those ship no CLDR data; this
library holds all of it, so that one process cannot mix two releases.

## What it carries today

**The root locale only**, and CLDR's locale-independent tables. CLDR 48.2,
Unicode 17.0.0, built by CLDR against time zone database 2026a.

| Header | What |
| --- | --- |
| `data.h` | `gloc_data_versions`; the UTF-16 string type |
| `numbers.h` | Numbering systems; root number symbols, patterns and grouping |
| `lists.h` | Root list patterns and list separator |
| `dates.h` | Root Gregorian names, patterns, skeletons and interval formats |
| `date_names.h` | The root names as `chron`'s date formatter asks for them |
| `collation.h` | The root collation table, for the collator in `unicode` |
| `tables.h` | Aliases, likely subtags, parent locales, subtag validity, language matching, plural rules, week and hour data, currency digits, script direction, metazones |
| `core.h`, `allocator.h`, `libver.h` | Result codes, version, allocator |
| `locale.h` | All of the above |

**Not yet:** any other locale, locale packs, parsing or matching locale
identifiers, evaluating plural rules, collation tailorings, other calendars,
compact and currency formats, display names, segmentation data, and formatting
services. A date in the root locale is formatted by `chron` with a pattern of
`dates.h` and the names of `date_names.h`. [documentation/design.md](documentation/design.md) plans
each of them. No interface is stable until the suite's first release.

```c
const GLOC_NumberData * n = gloc_root_number_data(NULL);   /* "latn" */
const GLOC_DateData * d = gloc_root_date_data(NULL);       /* "gregorian" */
const char * full = gloc_table_find(GLOC_TABLE_LIKELY_SUBTAGS, "en");
/* "en_Latn_US" */
```

Text is UTF-16 (`GLOC_String`), patterns are LDML patterns unchanged, and table
keys and values are ASCII. Everything returned is static, read-only data, safe
to read from any number of threads. `examples/version.c` is a complete program.

## Building

pkg-config is the only way the library finds another. It depends on `cutil`
(for the allocator) and `chron` (the date formatter `date_names.h` answers). The
tests also need `unicode`, whose collator reads the root collation table.

```bash
export PKG_CONFIG_PATH="<prefix>/share/pkgconfig"
tools/cldr/fetch.sh            # once; needed by the tests, not by the build
make test PREFIX=<prefix>
make install PREFIX=<prefix>
```

Pass `PREFIX` on every make. Once installed, a program links with
`pkg-config --cflags --libs ghoti.io-locale-0`.

The generated tables in `src/data/gen/` are committed, so **building needs
neither the network nor Python**. `make test` regenerates them from the pinned
release and fails if they differ, which is what needs the fetched data.

## Checks

| Target | What |
| --- | --- |
| `make test` | Unit tests; exported-symbol namespace, strict-aliasing, flag stamps, dependency edges, tables equal to the generator's output (run twice), examples, ASan+UBSan programs build |
| `make test-asan`, `make test-valgrind` | The tests under the sanitizers and Valgrind |
| `make check-gates` | Plants a defect where each gate looks and requires the gate to fail |
| `make check-oracle-icu` | The compiled-in data against ICU, classified differences only (needs a container engine) |
| `make check-oracle-dates` | The default date and time formats against V8 and ICU (needs a container engine) |
| `make fuzz` | libFuzzer over every lookup (needs clang) |
| `make size-report` | Bytes of the compiled-in data |

## License

LGPL-3.0-only for the code. `COPYING` holds the GPL-3.0 and `COPYING.LESSER`
the LGPL-3.0 that is written as additional permissions on top of it. The data
is CLDR's, under the Unicode License V3; see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Contributions are not being
accepted at this time; `CONTRIBUTING.md` says why. `SECURITY.md` says how to
report a vulnerability.
