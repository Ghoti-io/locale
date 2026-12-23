# Ghoti.io Locale

Facts about the world's languages and regions, built into a C library: how to
sort names, which day starts the week, which scripts run right to left, how many
decimals a currency has. The facts come from the Unicode Consortium's
[CLDR](https://cldr.unicode.org/), the same source that browsers and phones use.

It is written in C17, works from C++, and is part of the
[Ghoti.io suite](https://github.com/Ghoti-io/suite).

> **This library is at an early stage.** It holds the tables that cover every
> language and region, but the names and formats of only one locale: CLDR's
> language-neutral "root". There are no month names in French or number formats
> for Germany yet. The one exception is the names of time zones, in English.

## A first look

Sorting by byte puts `Zoe` before `apple` and `Émile` after everything. This
program, `sort.c`, sorts the way a person would:

```c
#include <ghoti.io/locale/collation.h>
#include <ghoti.io/unicode/collation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GUNI_CollationTable table;
static GUNI_Collator collator;

static int compare(const void * a, const void * b) {
  const char * left = *(const char * const *)a;
  const char * right = *(const char * const *)b;
  int order = 0;
  guni_collate_utf8(&collator, left, strlen(left), right, strlen(right),
      GUNI_INVALID_REPLACE, NULL, NULL, &order);
  return order;
}

int main(void) {
  // Locale has the order. Unicode has the rules that use it.
  const GLOC_CollationData * data = gloc_root_collation();
  if (guni_collation_table_open(&table, data->bytes, data->size, NULL)
          != GUNI_OK
      || guni_collator_init(&collator, &table, NULL) != GUNI_OK) {
    return 1;
  }

  const char * names[] = {"Zoe", "apple", "Émile", "Frank", "emily"};
  size_t count = sizeof(names) / sizeof(names[0]);
  qsort(names, count, sizeof(names[0]), compare);

  for (size_t i = 0; i < count; i++) {
    printf("%s\n", names[i]);
  }
  return 0;
}
```

It prints:

```
apple
Émile
emily
Frank
Zoe
```

## Get it

Locale comes with the Ghoti.io suite. Follow the
[suite's instructions](https://github.com/Ghoti-io/suite) to build and install
the libraries, then compile your program with:

```bash
cc -o sort sort.c $(pkg-config --cflags --libs ghoti.io-locale-0 ghoti.io-unicode-0)
```

Leave out `ghoti.io-unicode-0` if you don't sort. The suite's "Use a library in
your program" section covers the setup this command needs.

## What's in the box

The headers live under `<ghoti.io/locale/...>`.
[`locale.h`](include/ghoti.io/locale/locale.h) includes them all.

For every language and region:

| I want to... | Header | Start with |
| --- | --- | --- |
| Look up a fact about a language, region, script or currency | [`tables.h`](include/ghoti.io/locale/tables.h) | `gloc_table_find()` |
| Get the digits of a writing system, such as Arabic or Thai | [`numbers.h`](include/ghoti.io/locale/numbers.h) | `gloc_numbering_system_find()` |

In English only:

| I want to... | Header | Start with |
| --- | --- | --- |
| Name a time zone, such as "Eastern Daylight Time" | [`zone_names.h`](include/ghoti.io/locale/zone_names.h) | `gloc_english_zone_name()` |

For the root locale only:

| I want to... | Header | Start with |
| --- | --- | --- |
| Sort strings in the standard order | [`collation.h`](include/ghoti.io/locale/collation.h) | `gloc_root_collation()` |
| Get number symbols and patterns | [`numbers.h`](include/ghoti.io/locale/numbers.h) | `gloc_root_number_data()` |
| Get date patterns, and month and day names | [`dates.h`](include/ghoti.io/locale/dates.h) | `gloc_root_date_data()` |
| Give those names to Chron, to print a date | [`date_names.h`](include/ghoti.io/locale/date_names.h) | `gloc_root_date_names()` |
| Get the patterns that join a list | [`lists.h`](include/ghoti.io/locale/lists.h) | `gloc_root_list_patterns()` |

## Look up a fact

```c
#include <ghoti.io/locale/tables.h>
#include <stdio.h>

int main(void) {
  const char * regions[] = {"US", "GB", "EG"};
  for (int i = 0; i < 3; i++) {
    const char * day = gloc_table_find(GLOC_TABLE_WEEK_FIRST_DAY, regions[i]);
    if (!day) {
      // Not listed, so use the entry for the whole world.
      day = gloc_table_find(GLOC_TABLE_WEEK_FIRST_DAY, "001");
    }
    printf("%s: %s\n", regions[i], day);
  }

  printf("Arabic script: %s\n",
      gloc_table_find(GLOC_TABLE_SCRIPT_DIRECTION, "Arab"));
  printf("en is short for %s\n",
      gloc_table_find(GLOC_TABLE_LIKELY_SUBTAGS, "en"));
  return 0;
}
```

It prints:

```
US: sun
GB: mon
EG: sat
Arabic script: rtl
en is short for en_Latn_US
```

[`examples/version.c`](examples/version.c) prints the version of the data and
some of the root locale's values.

## Good to know

- **Nothing needs freeing.** Everything you get back is constant data that lives
  as long as the library, and any thread may read it.
- **`NULL` means there is no such entry.** Check for it before you print.
- **Tables are plain strings.** A key is spelled exactly as CLDR spells it, with
  underscores: `en_US`, not `en-US`. A value may hold several facts, and the
  comment beside each table in `tables.h` says how it is laid out.
- **Names and patterns are UTF-16.** They come as a pointer and a length
  (`GLOC_String`), with no zero at the end. The names of time zones are ordinary
  UTF-8 strings.
- **This library holds data; others apply it.**
  [Unicode](https://github.com/Ghoti-io/unicode) sorts, and
  [Chron](https://github.com/Ghoti-io/chron) prints dates.
- **It never looks at the computer's settings.** The answers are the same
  everywhere.

## Learn more

[Design](documentation/design.md) covers what is built, what is planned, and how
the tables are made. For the full reference, run `make docs` and open
`docs/html/index.html`.

## Platforms and status

Locale has not had its first release, so its API can still change. The data is
CLDR 48.2, for Unicode 17.0; `gloc_data_versions()` reports the versions.

Not there yet: every locale but root, understanding locale names such as
`fr-CA`, choosing plural forms, sort orders for one language, calendars other
than the Gregorian, currency formats, and the names of languages and countries.

| Platform | State |
| --- | --- |
| Linux | The main platform, tested with every change |
| Windows, macOS | The Makefile has support for them, but it has not been tried |

## Working on Locale

Locale needs [CUtil](https://github.com/Ghoti-io/cutil), for its memory
allocator, and [Chron](https://github.com/Ghoti-io/chron), whose date formatter
it supplies with names. The tests also need
[Unicode](https://github.com/Ghoti-io/unicode) and
[GoogleTest](https://github.com/google/googletest). The suite installs the
Ghoti.io libraries for you.

From the directory that holds `suite/` and `libs/`, after a local install:

```bash
export PKG_CONFIG_PATH="$PWD/.local/share/pkgconfig"
libs/locale/tools/cldr/fetch.sh    # once: downloads the CLDR files the tests use
make -C libs/locale test PREFIX="$PWD/.local"
```

Building the library needs no download, because the finished tables are in the
repository.

| Command | What it does |
| --- | --- |
| `make test` | Runs the tests, and checks the tables against the CLDR files |
| `make test-asan` | Runs the tests with memory and undefined-behavior checks |
| `make check-oracle-icu` | Compares the data with ICU's (needs containers) |
| `make gen-cldr-tables` | Rebuilds the tables from the CLDR files |
| `make size-report` | Shows how large each table is |
| `make help` | Lists everything else |

## License

LGPL-3.0-only for the code. See [COPYING.LESSER](COPYING.LESSER) for the
license, and [COPYING](COPYING) for the GPL text it is written as additional
permissions on top of. The data is CLDR's, under the Unicode License V3; see
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Contributions are not being accepted at this time; see
[CONTRIBUTING.md](CONTRIBUTING.md) for what is useful instead.
[SECURITY.md](SECURITY.md) says how to report a vulnerability.
