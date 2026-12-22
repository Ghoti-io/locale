// SPDX-License-Identifier: LGPL-3.0-only
//
// Copyright (C) 2026 Corey Pennycuff
//
// This file is part of Ghoti.io Locale.
//
// V8's answers to the questions gloc_dates.c reads: Date.prototype's
// toLocaleDateString, toLocaleTimeString and toLocaleString with no options but
// the zone.
//
//     node v8_dates.js zones
//     node v8_dates.js merged
//     node v8_dates.js <locale> < questions
//
// V8 has no root locale to ask. "und" is not among its supported locales and
// resolves to the default, en-US, and "root" is a RangeError. The locale is one
// that takes its patterns and names from root unchanged; whether it does is
// what comparing it with ICU's own root answers.

"use strict";

const { versions } = process;
if (process.argv[2] === "zones") {
  console.log(Intl.supportedValuesOf("timeZone").join("\n"));
  process.exit(0);
}
// The zones that share every offset before 1970 with another zone, asked every
// 37 days from 1880. The zone database can be built with such zones merged into
// one or with each one's own history, and V8's is the first.
if (process.argv[2] === "merged") {
  const groups = new Map();
  for (const zone of Intl.supportedValuesOf("timeZone")) {
    const offsets = [];
    for (let day = -32872; day < 0; day += 37) {
      offsets.push(Temporal.Instant.fromEpochMilliseconds(day * 86400000)
        .toZonedDateTimeISO(zone).offsetNanoseconds / 1e9);
    }
    const key = offsets.join();
    groups.set(key, [...(groups.get(key) ?? []), zone]);
  }
  for (const zones of groups.values()) {
    if (zones.length > 1) console.log(zones.join("\n"));
  }
  process.exit(0);
}
const locale = process.argv[2];
if (Intl.DateTimeFormat.supportedLocalesOf(locale).length !== 1) {
  console.error(`v8_dates: V8 does not support ${locale}`);
  process.exit(2);
}
console.error(`V8 ${versions.v8}, locale ${locale}: CLDR ${versions.cldr}, ` +
  `ICU ${versions.icu}, zones ${versions.tz}`);
const out = [];
for (const line of require("fs").readFileSync(0, "utf8").trimEnd().split("\n")) {
  const [timeZone, millis] = line.split("\t");
  const date = new Date(Number(millis));
  try {
    const { offsetNanoseconds } = Temporal.Instant
      .fromEpochMilliseconds(Number(millis)).toZonedDateTimeISO(timeZone);
    out.push([offsetNanoseconds / 1e9, date.toLocaleDateString(locale, { timeZone }),
      date.toLocaleTimeString(locale, { timeZone }),
      date.toLocaleString(locale, { timeZone })].join("\t"));
  } catch (e) {
    if (!(e instanceof RangeError)) throw e;
    out.push("(no zone)\t\t\t");
  }
}
console.log(out.join("\n"));
