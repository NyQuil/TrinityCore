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

#include "StringFormat.h"
#include <catch2/catch.hpp>

TEST_CASE("StringFormat formats printf style", "[StringFormat]")
{
    CHECK(Trinity::StringFormat("no arguments") == "no arguments");
    CHECK(Trinity::StringFormat("%s has %u gold", "player", 15u) == "player has 15 gold");
    CHECK(Trinity::StringFormat("%.2f", 1.5) == "1.50");
    CHECK(Trinity::StringFormat("%05d", 42) == "00042");
    CHECK(Trinity::StringFormat("%s", std::string("std::string argument")) == "std::string argument");
}

TEST_CASE("StringFormat accepts a std::string format", "[StringFormat]")
{
    std::string const format = "%s-%s";
    CHECK(Trinity::StringFormat(format, "left", "right") == "left-right");
}

TEST_CASE("IsFormatEmptyOrNull detects unusable formats", "[StringFormat]")
{
    CHECK(Trinity::IsFormatEmptyOrNull(static_cast<char const*>(nullptr)));
    CHECK_FALSE(Trinity::IsFormatEmptyOrNull("format"));

    CHECK(Trinity::IsFormatEmptyOrNull(std::string()));
    CHECK_FALSE(Trinity::IsFormatEmptyOrNull(std::string("format")));
}
