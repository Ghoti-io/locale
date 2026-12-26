# Design of Ghoti.io Locale

This library holds the Unicode Common Locale Data Repository (CLDR) for the
Ghoti.io libraries, and the services that are nothing but data lookup. Its
first consumer is the suite's ECMAScript engine, for the locale-sensitive
methods of the language and later for ECMA-402 (`Intl`).

This document describes what is built and plans everything that is not, so that
a later part is never designed around an earlier one's shortcut. The governing
specifications are UTS 35 (LDML), UTS 10 (collation), UAX 29 (segmentation)
and ECMA-402.

## 1. What belongs here

**Every byte of CLDR-derived data lives in this library; every algorithm lives
in the library of its domain** and takes the data as arguments.

| Library | Owns |
| --- | --- |
| `unicode` | Collation over a table it is given; segmentation; case mapping; normalization |
| `math` | Decimal rounding; a number pattern applier over a pattern and symbols it is given |
| `chron` | Calendars; a date pattern formatter over names it is given; the time zone database |
| `locale` | The data for all of the above; locale identifiers and negotiation; plural rules; list, relative-time, duration, unit and currency patterns; display names; skeleton matching; zone names. It composes the others into complete services |

Splitting the data would put one locale's inheritance chain, which always ends
at root, under two pins. Keeping the algorithms where they are keeps those
libraries usable without locale data.

An edge to `unicode` or `math` is added by the commit that first calls it.
Today the library depends on `cutil` and `chron`. `chron` is there for
`gloc_root_date_names()`, which answers the questions its formatter asks (section
7.3); `chron` takes names from any provider and knows nothing of this library, so
there is no cycle. The root collation table is bytes for `unicode`'s collator, and
the caller hands them over. The tests link `unicode` to read it, which is
`TEST_DEPS` in the Makefile and not an edge of the library.

## 2. The parts, and their state

| Part | What | State |
| --- | --- | --- |
| LO-1 | The library, the pinned release, the generator, root and the core tables compiled in, the version query | Built (section 3) |
| LO-2 | Packs, their validator and fuzzer, data sets, loading, embedding, subsets, size reports | Planned (section 6); `make size-report` is the only piece |
| LO-3 | Locale identifiers: parsing, canonicalization, extensions, likely subtags, matching | Planned; its data is built |
| LO-4 | Locale information and the enumerations of `Intl.supportedValuesOf` | Planned; week, hour-cycle, calendar, direction and currency data are built |
| LO-5 | Collation tables and service | The root table is built (section 3.5); the tailorings and the service are planned (section 7.2) |
| LO-6 | Number formatting service | Root symbols, patterns, numbering systems and grouping built; compact forms, currencies, units, ranges and every locale planned (section 7.1) |
| LO-7 | Plural rules and ranges | Planned; the rules are carried as text |
| LO-8 | Date and time formatting service | Root Gregorian names and patterns built, and given to `chron`'s formatter; the long names of zones in English built (section 3.6); other calendars, every other form of zone name, skeleton matching and every locale planned (section 7.3) |
| LO-9 | List patterns | Root patterns built; joining, as typed parts, and every locale planned |
| LO-10 | Relative-time data and formatting | Planned |
| LO-11 | Duration formatting data | Planned |
| LO-12 | Display names | Planned |
| LO-13 | Segmentation tailorings, sentence suppressions, dictionary segmenter | Planned. The dictionaries' word lists are third-party data whose source needs a decision first; the segmenter is written from UAX 29 and published descriptions, from no other implementation's source |
| LO-14 | The calling contract of every service | Planned (section 8); today's accessors already meet its rules for text, state and environment |
| LO-15 | The system's preferred locale, as an explicit call | Planned, on Linux and Windows first |

## 3. What is built

### 3.1 The pin

`tools/cldr/CLDR_RELEASE` names the release, `UNICODE_VERSION` the Unicode
version its data declares, `TZDATA_RELEASE` the time zone database CLDR was
built with, and `MANIFEST` the digest of every file fetched.
`tools/cldr/fetch.sh` downloads them into `third_party/`, which is not
committed. The CLDR data zip is checked against the SHA-512 the Unicode
Consortium publishes for `core.zip`, the same bytes; the published line under
the name `cldr-common-48.2.zip` is that of a different file.

**The Unicode version is read from the root collation files**, the data that
depends on it. CLDR 48's `ldmlSupplemental.dtd` still declares 16.0.0 in a
fixed attribute beside collation data built from UCA 17.0.0, so the DTD is not
believed.

**The time zone release** is stated by no data file of the release; CLDR
records it in its source tree (`tools/cldr-code/.../data/tzdb/version` at the
release tag), which is fetched and pinned like the data.

Moving the pin is one change: the pins, the regenerated tables, and a re-run of
the ICU comparison. It moves with the suite's Unicode version, never ahead of
or behind it.

### 3.2 The generator

`tools/cldr/gen_tables.py` reads the release zip and writes `src/data/gen/`.
The output is committed, so a build needs neither the network nor Python.

- Two runs give identical bytes; `make check-cldr-tables` runs it twice with
  different hash seeds and compares both with the committed files.
- LDML `alias` elements in `root.xml` are followed, so an aliased width or
  numbering system holds what its target holds.
- An element the generator expects and does not find stops it. No table is
  emitted with a value silently missing.
- `root.xml` alternates (`alt="..."`) are not taken; the plain form is.

### 3.3 Data shapes

Text is UTF-16 (`GLOC_String`: code units and a length, with a terminator
beyond the length), because the first consumer formats in UTF-16. The English
zone names are the exception, with their reason in section 3.6. Every string
is well-formed. Patterns are LDML patterns, unchanged. Table keys and values
are ASCII.

Data is static and constant. No accessor allocates, locks, reads the
environment or the C locale, or touches a file, so any number of threads may
read at once.

"No such thing" is NULL, false or 0. `gloc_root_number_data` answers NULL both
for an unknown identifier and for an algorithmic numbering system, which has
no digits to format with; `gloc_numbering_system_find` tells them apart.

The core tables are given as keys and values, as CLDR states them, under one
lookup. That is complete data with no interpretation. LO-3, LO-4 and LO-7 put
typed calls over it, and change its representation in place where evaluating
it needs that (plural rules become a compiled program).

### 3.4 Root values chosen from more than one candidate

- **Default date and time patterns.** ECMA-402's result for `und` with default
  options is found by matching numeric year, month and day, and hour, minute
  and second, against root's available formats, not root's medium style. The
  hour cycle is that of `und`'s region, and UTS 35 gives a locale with no
  region the one Add Likely Subtags produces, `US`: 12-hour, as ICU does for
  root. Both skeletons (`yMd`, `hms`) are in root's formats exactly, and they
  are joined with the short date-time format because the month is numeric:
  `y-MM-dd h:mm:ss a`. Root's own time styles are 24-hour and are kept as
  they are. The generator stops if a release loses either skeleton, since
  that needs a skeleton matcher.
- **List separator.** `gloc_root_list_separator` is what CLDR's root list
  pattern holds between its fields, `", "`. ECMA-262 leaves the separator of
  `Array.prototype.toLocaleString` to the implementation; browsers use `","`
  in every locale they resolve. The data here is CLDR's. Which of the two a
  host joins with is the host's decision.
- **`und` is not a locale an ICU-based engine supports.** V8 given `und`
  resolves to its own default locale, so its answers are no reference for root.
  ICU's C API opened on the root bundle is (section 4).

### 3.5 The root collation table

`gloc_root_collation` answers CLDR's root collation in the table format that
`unicode` specifies (`documentation/collation-table.md` there) and its
`guni_collation_table_open` reads in place. `tools/cldr/gen_collation.py` writes
it; `gen_tables.py` runs that and emits the bytes as an array of `uint8_t`,
because the format is little-endian on every machine.

- **The source is `FractionalUCA.txt`**, which holds everything the table needs
  that `allkeys_CLDR.txt` does not: the boundaries between reorderable groups,
  the lead weight of numbers, case bits, the prefix rules of the Catalan middle
  dot, and the order of Han characters. The conformance files, which are made
  from `allkeys_CLDR.txt`, check the one against the other.
- **Weights are integers with gaps.** Fractions mean only an order, so each
  level's distinct weights are sorted and spaced out. A tailoring puts its
  characters in the gaps and leaves the root as it is. The gaps were sized by
  CLDR 48.2's own tailorings: at most 103 secondary and 43 tertiary weights in
  one place, and, outside Han, 1,170 primaries (the emoji order), where 4,096
  values separate two of the root's.
- **Tailored Han characters have a range of their own**, 2^28 wide, at the
  start of the Hani group: what CLDR's rules call `[last regular]`. The longest
  order there has 102,090 characters (Chinese by strokes). They are reordered
  with the script, as they have to be.
- **Han characters are in radical-stroke order**, from the `[radical]` lines.
  UTS #10's implicit weights are the other order the root may have, and would
  save about 0.4 MB. CLDR's data and ICU have the first, and a Chinese or
  Japanese tailoring falls back on it for characters it does not name.
- **A character with no weight sorts by code point**, after every script, and
  so does an unpaired surrogate.
- **The scripts' codes** come from `scriptMetadata.txt`, by the sample
  character that names each boundary. Hrkt, Hira and Kana are one group, as are
  Hani, Hans and Hant.
- Mappings of characters that decompose are left out, since text is decomposed
  before it is looked up. Which those are is read from `UnicodeData.txt`, which
  is pinned with the release and is of the Unicode version it declares.
- **The identity** in the header is from the SHA-256 of the contents, so that a
  tailoring made over one root cannot be opened over another.

The table is 704,708 bytes. Opening it checks every one, which took 0.32 ms on
an x86-64 machine: a caller opens it once and keeps the result.

### 3.6 The English names of time zones

`gloc_english_zone_name` answers "Eastern Daylight Time" for `America/New_York`.
ECMA-262 leaves the name that `Date.prototype.toString` writes to the
implementation, and every browser writes CLDR's long name in the user's
language. An engine that carries no locale but root still has to write
something there, and the English name is what programs that read the text expect.
So this one table of English is compiled in, ahead of the packs. When packs
exist, a zone's name in a locale is a lookup in its data, and this call stays
as the one that needs no pack.

- **The metazone is the one in use now**, the use CLDR gives no end, and not the
  one of an instant. V8, SpiderMonkey and JavaScriptCore were each asked for
  598 zones at 19 instants from 1870 to 2050, and in none does the name follow
  the instant. UTS 35 would have it follow; a formatter with a zone name in its
  pattern (section 7.3) needs the instant and reads `GLOC_TABLE_METAZONE`.
- **A name of the zone's own comes first**, for each season apart: CLDR names
  London's summer itself and leaves its winter to the metazone GMT.
- **The season is "clocks ahead", as CLDR means it.** The time zone database marks
  Ireland's winter as daylight saving, with a negative offset, and Morocco's
  Ramadan; CLDR's names suppose the opposite. Passing the
  database's flag would name an Irish summer "Greenwich Mean Time". The
  parameter is therefore named for the season and not for the flag.
- **No name is NULL**, and no name is made up: CLDR's fallback for a zone without
  one is its offset, which the caller has and the library does not.
- **Links** are those of CLDR's BCP 47 table, which lists each with the zone it
  stands for. A test holds them to `chron`'s embedded database: a link has a name if its
  target has one.
- **UTF-8**, terminated, because it goes into `chron`'s writer, whose text is UTF-8.
  The generator refuses a name of more than 128 bytes or with a parenthesis left
  over, which that writer would refuse later.

563 identifiers have a name. The table is 16,767 bytes: 13,389 of identifiers
and names, each once, and three 16-bit offsets for an identifier.

### 3.7 The default date patterns of English

`gloc_english_default_date_patterns` answers `M/d/y`, `h:mm:ss a` and the two
joined by a comma. A script engine with no locale service writes a date with
them: ECMA-402 leaves the locale of an unchosen one to the implementation, and
the browsers and Node answer with the United States' conventions, not with the
root locale's `y-MM-dd`. The three are compiled in ahead of the packs, as the
English zone names are.

They are CLDR's `en`: the available formats `yMd` and `hms`, and the short
date-time format, which ECMA-402 takes where the month is a number. `hms` is
taken from its `ascii` alternate, with U+0020 before the day period where the
plain form has U+202F; Firefox, Chrome's engine and Node all write U+0020. The
day periods are not copied: the generator stops if English's `AM` and `PM` are
not root's.


## 4. Testing

- Unit tests hold values written from the CLDR files, so that a generator
  reading the wrong attribute cannot agree with itself, and check the shape of
  every table: sorted, unique keys, every key found.
- `make check-oracle-icu` compares the compiled-in data with ICU 78.3, which
  carries CLDR 48.0: number symbols and patterns, numbering system digits,
  list joining, date names and patterns, likely subtags, week data, currency
  digits, plural categories and metazones, and the English names of every zone
  and link ICU knows (638) for both seasons. Every difference is either fixed or
  named in `tools/oracle/compare.py` with its reason.
- The root collation table passes CLDR's `CollationTest_CLDR_NON_IGNORABLE` and
  `CollationTest_CLDR_SHIFTED` (206,298 and 227,809 strings) in every
  `make test`. They are read from the fetched release.
- `make check-oracle-icu` also compares the order of strings with ICU's: every
  assigned character with the next one at three strengths, and 300,000 pairs of
  strings under random settings and reorderings, 799,290 pairs in all. ICU
  answers from its sort keys and from `ucol_strcoll`, which disagree with each
  other in 138 of them; the library has to agree with one. It does in all but
  8, which are one choice that UTS #35 leaves open (U+FFFE at the fourth level).
- `make check-oracle-dates` compares the three default formats of und (date,
  time, date and time), formatted by `chron` with this library's patterns and
  names, with V8 14.6 and with ICU 78.3's root, both on CLDR 48.0. It asks
  21,318 questions: 418 zones by 51 instants, over the whole of ECMAScript's
  range. All 63,954 texts agree. V8 cannot be asked for the root locale: it
  resolves und to its default, en-US, and refuses `root`. It is asked for `lkt`
  and `vai`, whose dates CLDR leaves to root, and ICU's own root shows that they
  do. Offsets that differ come from the time zone database, not from the
  formats, and are counted apart. Either the two sides have different releases of
  it, or the host's was built with a separate history before 1970 for zones that
  V8's merges. The text of those questions is compared at the reference's offset.
- `tests/fuzz/fuzz_lookup.cpp` drives every lookup with arbitrary keys and
  holds each to a linear scan. A unit test replays its corpus.
- `make check-gates` plants a defect where each gate looks and requires the
  gate to fail.

As each later part arrives it brings its own reference: CLDR's canonicalization
and likely-subtags test files (LO-3), the plural samples (LO-7), and CLDR's date-time test data
(LO-8), with ICU differentials per locale.

## 5. Size

Only root, the core tables and the English zone names are compiled in. `make size-report` prints what
they cost. Budgets are set from measurements once packs exist, and a gate then
holds each published figure.

## 6. Packs and data sets (LO-2)

Every other locale reaches a program as a **pack**: one contiguous,
little-endian, position-independent byte range, read in place.

- A header: magic, container kind, format version, producer, CLDR release,
  Unicode version, time zone release, content hash.
- A directory of (locale, category) sections with offset, length and hash, and
  the list of locales the pack is complete for.
- Sections holding a locale's differences from its parent, strings pooled.
- Categories a host may leave out: `collation`, `collation-han`, `numbers`,
  `currencies`, `units`, `dates`, `zones`, `lists`, `relative`, `names`,
  `segmentation`, `dictionaries`; `core` is compiled in.
- Patterns are stored parsed, plural rules as a small program, collation
  tailorings as tables. No rule parser runs at run time.

A pack is untrusted input: every bound, offset, hash, string and parent link
is validated before a section is readable, limits are checked first, and the
validator has a fuzzer. A reader answers *corrupt* only for bytes that break
the format they claim, and *unsupported*, naming what it met, for a
well-formed pack it cannot use.

A **data set** is built by the host from the compiled-in packs plus any it
adds, then sealed: immutable, atomically reference-counted, shared between
threads without a lock. It holds views into bytes the host keeps alive. Adding
a pack of another release or Unicode version is refused, as is one locale's
section present twice with different content. A locale is available to a
service only when the set holds every category that service needs; nothing
falls back silently to root.

Packs come from three places: files installed beside the library (loaded by an
explicit call with a directory), bytes the host supplies, and an embed option
of the build. The library never searches for them.

When data sets arrive, the `gloc_root_*` accessors are replaced, before the
first release, by lookups on a data set and a locale; the compiled-in set
answers for root as they do now.

## 7. Contracts this library proposes to the algorithm libraries

Only the collator (section 7.2) exists yet. Each interface is owned and designed
by its library; this is what the data here needs of it. The data types are not shared: each
library declares its own, and this library fills them.

### 7.1 `math`: a number pattern applier

Takes a description and a rounded value, and writes typed parts.

- **This library parses CLDR patterns**, into the applier's list of tokens
  (literal, number, sign, percent, currency, unit, compact, exponent): the
  applier needs no pattern syntax. It also chooses among patterns (negative,
  sign display, currency spacing next to the digits, NaN and infinity).
- The description: the two token lists; the symbol strings; ten digit code
  points, which may be outside the BMP; primary and secondary grouping sizes
  and the minimum grouping digits. A pattern that has no grouping, such as
  root's `#E0`, means none, whatever the decimal pattern's sizes are.
- The value: digits and a power of ten, already rounded.
- The output: ECMA-402's parts, resumably, so that no second formatter is
  needed for `formatToParts`.
- **Text.** The data here is UTF-16 and so is the first consumer. An applier
  over UTF-8 is usable, since every string here is well-formed and the longest
  CLDR symbol is under 64 bytes, but it costs a conversion each way and part
  offsets have to be counted again; taking and giving UTF-16 is preferred.
- CLDR also has scientific patterns with a signed exponent of a minimum width
  (`E+000`, in one variant locale of 48.2) and a superscript form of the
  exponent. ECMA-402 uses neither.

`GLOC_NumberData` carries every input named here. Root formatting is this call
with root data.

### 7.2 `unicode`: collation over a table

Built: `<ghoti.io/unicode/collation.h>`. The collator takes its table and its
attributes as arguments, compares UTF-16 or UTF-8 in bounded work per call, and
specifies the table format. Normalization is not an attribute: text is always
compared as if it were normalized, which is what UTS #10 defines.

What remains of LO-5 is here:

- **Tailorings**, compiled from CLDR's rules by a generator that runs over the
  root's weights, one table for each locale and collation type, in packs. The
  format holds all that CLDR's rules use: `<<<<`, contractions, expansions,
  prefixes, `[before]`, `[suppressContractions]` (a context list that leaves out
  the base's), settings, and `[reorder]`. `[import]` is the generator's to
  resolve. A tailoring names the root it was made over by identity, so a pack of
  another release is refused.
- **The service**: choosing a table for a locale and the `co`, `kn` and `kf`
  extensions, and opening it once for a data set.

### 7.3 `chron`: a date pattern formatter

Built, for root and the Gregorian calendar. `gchron_format_pattern_utf16()` takes
the LDML pattern, a names provider and ten digit code points, and writes typed
parts in UTF-16. The provider is asked for a name by field, context, width and
index, and answers with a borrowed UTF-16 slice or nothing.
`gloc_root_date_names()` is that provider.

What it does not answer, and why:

- **Noon, midnight and the parts of a day.** Root has no words for them; `chron`
  then writes AM or PM, as UTS 35 says.
- **Zone names.** Root has none, so a zone is written as its offset. The English
  names of section 3.6 are not root's and are not given for them.
- **The zero offset's own form.** CLDR's `gmtZeroFormat` is in `GLOC_DateData`,
  but ICU has written `GMT+0` and `GMT+00:00` since CLDR 48, whose UTS 35 gives
  those in its table of zone letters.
- **Another calendar's eras, months and quarters.** They come with that
  calendar's data.

The week is the one of the region likely subtags give und, US: Sunday first, one
day in the first week. A Gregorian year before the common era is written as its
year of era with no era beside it, because the default patterns ask for none;
V8 and ICU write the same.

Remaining for the service: every other locale and calendar, zone names, day
period rules, matching a skeleton to a pattern, and intervals.

## 8. The calling contract of services (LO-14)

Every service, once built:

- takes and gives UTF-16 code units, with a stated result for a lone surrogate;
- resolves options and locale to a position-independent record of bounded
  size, and is otherwise stateless;
- takes scratch memory from an allocator the caller passes;
- chunks or resumes work that grows with the input, with its state in caller
  memory;
- has no global mutable state, and reads neither the environment nor the C
  locale.

`GLOC_Result` and `gloc_allocator_default` are here for those calls.

## 9. The system locale (LO-15)

A single explicit call that answers the system's preferred locale as a
language tag: from `LC_ALL`, `LC_MESSAGES` and `LANG` on Linux, and from the
user default locale on Windows. It is the one place the library reads the
environment, and nothing else in the library calls it.
