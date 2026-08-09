/*
 * Copyright (C) 2008-2016 TrinityCore <http://www.trinitycore.org/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "Common.h"
#include <catch2/catch.hpp>
#include <limits>

TEST_CASE("GetLocaleByName maps names to locales", "[Common][Locale]")
{
    CHECK(GetLocaleByName("enUS") == LOCALE_enUS);
    CHECK(GetLocaleByName("koKR") == LOCALE_koKR);
    CHECK(GetLocaleByName("ruRU") == LOCALE_ruRU);
    CHECK(GetLocaleByName("itIT") == LOCALE_itIT);
}

TEST_CASE("GetLocaleByName falls back to enUS", "[Common][Locale]")
{
    CHECK(GetLocaleByName("") == LOCALE_enUS);
    CHECK(GetLocaleByName("enGB") == LOCALE_enUS);
    CHECK(GetLocaleByName("unknown") == LOCALE_enUS);
    // the lookup is case sensitive
    CHECK(GetLocaleByName("ENUS") == LOCALE_enUS);
}

TEST_CASE("Every locale has a name and round trips", "[Common][Locale]")
{
    for (uint32 i = 0; i < TOTAL_LOCALES; ++i)
    {
        REQUIRE(localeNames[i] != nullptr);
        CHECK(GetLocaleByName(localeNames[i]) == LocaleConstant(i));
    }
}

TEST_CASE("Time constants are consistent", "[Common]")
{
    CHECK(MINUTE == 60);
    CHECK(HOUR == 60 * 60);
    CHECK(DAY == 24 * 60 * 60);
    CHECK(WEEK == 7 * DAY);
    CHECK(MONTH == 30 * DAY);
    CHECK(YEAR == 12 * MONTH);
    CHECK(IN_MILLISECONDS == 1000);
}

TEST_CASE("atoul and atoull parse decimal numbers", "[Common]")
{
    CHECK(atoul("42") == 42);
    CHECK(atoul("0") == 0);
    CHECK(atoul("not a number") == 0);
    CHECK(atoull("18446744073709551615") == UI64LIT(18446744073709551615));
}

TEST_CASE("finiteAlways replaces non finite values with zero", "[Common]")
{
    CHECK(finiteAlways(1.5f) == Approx(1.5f));
    CHECK(finiteAlways(std::numeric_limits<float>::infinity()) == 0.0f);
    CHECK(finiteAlways(std::numeric_limits<float>::quiet_NaN()) == 0.0f);
}
