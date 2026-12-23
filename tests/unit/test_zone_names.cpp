/**
 * @file
 *
 * The English names of time zones: values written from CLDR's files, the
 * lookup, and that the writer of dates takes every name.
 *
 * Copyright 2026 by Corey Pennycuff
 */

#include <gtest/gtest.h>

#include <ghoti.io/chron/chron.h>
#include <ghoti.io/locale/locale.h>

#include <cstring>
#include <string>
#include <vector>

namespace {

std::string behind(const char * zone) {
  const char * name = gloc_english_zone_name(zone, false);
  return name != nullptr ? name : "(none)";
}

std::string ahead(const char * zone) {
  const char * name = gloc_english_zone_name(zone, true);
  return name != nullptr ? name : "(none)";
}

struct Zone {
  std::string id;
  std::string canonical;
};

// Every zone chron's own database lists, links among them.
const std::vector<Zone> & zones() {
  static const std::vector<Zone> all = [] {
    std::vector<Zone> found;
    GCHRON_ZoneDb * db = nullptr;
    const char * const * ids = nullptr;
    size_t count = 0;
    EXPECT_EQ(gchron_zonedb_embedded(nullptr, nullptr, &db), GCHRON_OK);
    EXPECT_EQ(gchron_zonedb_list(db, &ids, &count), GCHRON_OK);
    for (size_t i = 0; i < count; i++) {
      const GCHRON_Zone * zone = nullptr;
      EXPECT_EQ(gchron_zonedb_zone(db, ids[i], &zone), GCHRON_OK);
      found.push_back({ids[i], gchron_zone_canonical_id(zone)});
    }
    gchron_zonedb_destroy(db);
    return found;
  }();
  return all;
}

} // namespace

TEST(ZoneNames, AZoneHasTheNamesOfTheMetazoneItUses) {
  EXPECT_EQ(behind("America/New_York"), "Eastern Standard Time");
  EXPECT_EQ(ahead("America/New_York"), "Eastern Daylight Time");
  EXPECT_EQ(behind("Australia/Lord_Howe"), "Lord Howe Standard Time");
  EXPECT_EQ(ahead("Australia/Lord_Howe"), "Lord Howe Daylight Time");
  EXPECT_EQ(behind("Asia/Kolkata"), "India Standard Time");
}

TEST(ZoneNames, TheMetazoneIsTheOneInUseNowAndNotAnEarlierOne) {
  // Central European Time until 1996.
  EXPECT_EQ(behind("Europe/Lisbon"), "Western European Standard Time");
  // Bering Time until 1983.
  EXPECT_EQ(behind("America/Adak"), "Hawaii-Aleutian Standard Time");
}

TEST(ZoneNames, ANameOfTheZonesOwnComesBeforeTheMetazones) {
  EXPECT_EQ(behind("Etc/UTC"), "Coordinated Universal Time");
  EXPECT_EQ(ahead("Europe/London"), "British Summer Time");
  EXPECT_EQ(behind("Europe/London"), "Greenwich Mean Time");
}

TEST(ZoneNames, IrelandsSummerNameIsTheOneForClocksAhead) {
  EXPECT_EQ(ahead("Europe/Dublin"), "Irish Standard Time");
  EXPECT_EQ(behind("Europe/Dublin"), "Greenwich Mean Time");
}

TEST(ZoneNames, ALinkHasTheNamesOfTheZoneItStandsFor) {
  EXPECT_EQ(ahead("US/Eastern"), "Eastern Daylight Time");
  EXPECT_EQ(behind("Asia/Calcutta"), behind("Asia/Kolkata"));
  EXPECT_EQ(behind("Zulu"), "Coordinated Universal Time");
  EXPECT_EQ(behind("UTC"), "Coordinated Universal Time");
  EXPECT_EQ(behind("GMT"), "Greenwich Mean Time");
}

TEST(ZoneNames, ANameIsUtf8) {
  EXPECT_EQ(behind("Indian/Reunion"), "R\xC3\xA9union Time");
  EXPECT_EQ(behind("Antarctica/DumontDUrville"),
      "Dumont d\xE2\x80\x99Urville Time");
}

TEST(ZoneNames, AZoneWithoutANameAnswersNull) {
  EXPECT_EQ(gloc_english_zone_name("Etc/GMT+5", false), nullptr);
  EXPECT_EQ(gloc_english_zone_name("Etc/GMT+5", true), nullptr);
  // A name for one season only.
  EXPECT_EQ(behind("Antarctica/Troll"), "Greenwich Mean Time");
  EXPECT_EQ(gloc_english_zone_name("Antarctica/Troll", true), nullptr);
  EXPECT_EQ(gloc_english_zone_name("Asia/Kolkata", true), nullptr);
}

TEST(ZoneNames, WhatIsNotAnIdentifierAnswersNull) {
  for (const char * id : {"", "America", "America/New_York ", "america/new_york",
           "America/New_Yor", "EST5", "\xFF", "Eastern Standard Time", "~"}) {
    EXPECT_EQ(gloc_english_zone_name(id, false), nullptr) << id;
    EXPECT_EQ(gloc_english_zone_name(id, true), nullptr) << id;
  }
  EXPECT_EQ(gloc_english_zone_name(nullptr, false), nullptr);
}

TEST(ZoneNames, EveryNameIsOneTheWriterOfADateTakes) {
  GCHRON_Instant epoch{};
  ASSERT_EQ(gchron_instant_from_unix_millis(0, &epoch), GCHRON_OK);
  size_t named = 0;
  size_t unnamed = 0;
  ASSERT_GT(zones().size(), 500u);
  for (const Zone & zone : zones()) {
    const char * id = zone.id.c_str();
    for (bool season : {false, true}) {
      const char * name = gloc_english_zone_name(id, season);
      if (name == nullptr) {
        unnamed++;
        continue;
      }
      named++;
      EXPECT_LE(std::strlen(name), GCHRON_ZONE_ID_MAX) << id;
      char text[256];
      size_t length = 0;
      ASSERT_EQ(gchron_write_ecmascript_string(&epoch, nullptr, name, text,
                    sizeof text, &length), GCHRON_OK) << id;
      EXPECT_EQ(std::string(text, length),
          "Thu Jan 01 1970 00:00:00 GMT+0000 (" + std::string(name) + ")");
    }
  }
  EXPECT_GT(named, 700u);
  EXPECT_GT(unnamed, 0u);
}

TEST(ZoneNames, AZoneIsWithoutANameOnlyWhereCldrHasNone) {
  size_t links = 0;
  for (const Zone & zone : zones()) {
    if (behind(zone.id.c_str()) != "(none)") {
      links += zone.id != zone.canonical;
      continue;
    }
    // A link that was lost would be found by the zone it stands for.
    EXPECT_EQ(behind(zone.canonical.c_str()), "(none)")
        << zone.id << " is a link to " << zone.canonical;
    // CLDR has the metazone Urumqi and no English name for it.
    const char * use =
        gloc_table_find(GLOC_TABLE_METAZONE, zone.id.c_str());
    const std::string history = use != nullptr ? use : "";
    EXPECT_TRUE(history.empty() || history.back() != ','
        || history == "Urumqi,,") << zone.id << " uses " << history;
  }
  EXPECT_GT(links, 100u);
}

int main(int argc, char ** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
