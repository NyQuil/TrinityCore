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

#include "ByteConverter.h"
#include <catch2/catch.hpp>
#include <cstring>

TEST_CASE("ByteConverter::apply reverses the byte order", "[ByteConverter]")
{
    SECTION("two bytes")
    {
        uint16 value = 0x1234;
        ByteConverter::apply(&value);
        CHECK(value == 0x3412);
    }

    SECTION("four bytes")
    {
        uint32 value = 0x11223344;
        ByteConverter::apply(&value);
        CHECK(value == 0x44332211);
    }

    SECTION("eight bytes")
    {
        uint64 value = UI64LIT(0x1122334455667788);
        ByteConverter::apply(&value);
        CHECK(value == UI64LIT(0x8877665544332211));
    }

    SECTION("applying it twice restores the value")
    {
        uint32 value = 0xDEADBEEF;
        ByteConverter::apply(&value);
        ByteConverter::apply(&value);
        CHECK(value == 0xDEADBEEF);
    }

    SECTION("a single byte is unchanged")
    {
        uint8 value = 0x42;
        ByteConverter::apply(&value);
        CHECK(value == 0x42);
    }
}

TEST_CASE("ByteConverter::apply works on floating point values", "[ByteConverter]")
{
    float value = 1.5f;
    uint32 asInteger;
    memcpy(&asInteger, &value, sizeof(value));

    ByteConverter::apply(&value);

    uint32 converted;
    memcpy(&converted, &value, sizeof(value));

    ByteConverter::apply(&asInteger);
    CHECK(converted == asInteger);
}

TEST_CASE("EndianConvert keeps values in host order", "[ByteConverter]")
{
    uint32 const original = 0x11223344;

    uint32 value = original;
    EndianConvert(value);
    EndianConvertReverse(value);

    // exactly one of both functions swaps the bytes, depending on the host endianness
    CHECK(value == 0x44332211);

    // converting back and forth always restores the original value
    EndianConvertReverse(value);
    EndianConvert(value);
    CHECK(value == original);
}

TEST_CASE("EndianConvert never touches single byte values", "[ByteConverter]")
{
    uint8 unsignedValue = 0x42;
    int8 signedValue = -2;

    EndianConvert(unsignedValue);
    EndianConvert(signedValue);
    EndianConvertReverse(unsignedValue);
    EndianConvertReverse(signedValue);

    CHECK(unsignedValue == 0x42);
    CHECK(signedValue == -2);
}
