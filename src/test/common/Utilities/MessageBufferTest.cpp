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

#include "MessageBuffer.h"
#include <catch2/catch.hpp>

TEST_CASE("A default MessageBuffer is empty and preallocated", "[MessageBuffer]")
{
    MessageBuffer buffer;

    CHECK(buffer.GetBufferSize() == 4096);
    CHECK(buffer.GetActiveSize() == 0);
    CHECK(buffer.GetRemainingSpace() == 4096);
    CHECK(buffer.GetReadPointer() == buffer.GetBasePointer());
    CHECK(buffer.GetWritePointer() == buffer.GetBasePointer());
}

TEST_CASE("Writing and reading moves the pointers", "[MessageBuffer]")
{
    MessageBuffer buffer(16);
    uint8 const data[] = { 1, 2, 3, 4 };

    buffer.Write(data, sizeof(data));

    CHECK(buffer.GetActiveSize() == 4);
    CHECK(buffer.GetRemainingSpace() == 12);
    CHECK(buffer.GetWritePointer() == buffer.GetBasePointer() + 4);
    CHECK(std::equal(data, data + 4, buffer.GetReadPointer()));

    buffer.ReadCompleted(2);
    CHECK(buffer.GetActiveSize() == 2);
    CHECK(buffer.GetReadPointer()[0] == 3);
}

TEST_CASE("Writing nothing is a no-op", "[MessageBuffer]")
{
    MessageBuffer buffer(8);

    buffer.Write(nullptr, 0);
    CHECK(buffer.GetActiveSize() == 0);
}

TEST_CASE("Normalize discards already read data", "[MessageBuffer]")
{
    MessageBuffer buffer(16);
    uint8 const data[] = { 1, 2, 3, 4 };
    buffer.Write(data, sizeof(data));
    buffer.ReadCompleted(2);

    buffer.Normalize();

    CHECK(buffer.GetActiveSize() == 2);
    CHECK(buffer.GetReadPointer() == buffer.GetBasePointer());
    CHECK(buffer.GetBasePointer()[0] == 3);
    CHECK(buffer.GetBasePointer()[1] == 4);
    CHECK(buffer.GetRemainingSpace() == 14);
}

TEST_CASE("Normalize of a fully read buffer resets it", "[MessageBuffer]")
{
    MessageBuffer buffer(16);
    uint8 const data[] = { 1, 2 };
    buffer.Write(data, sizeof(data));
    buffer.ReadCompleted(2);

    buffer.Normalize();

    CHECK(buffer.GetActiveSize() == 0);
    CHECK(buffer.GetWritePointer() == buffer.GetBasePointer());
    CHECK(buffer.GetRemainingSpace() == 16);
}

TEST_CASE("EnsureFreeSpace grows a full buffer only", "[MessageBuffer]")
{
    MessageBuffer buffer(10);

    buffer.EnsureFreeSpace();
    CHECK(buffer.GetBufferSize() == 10);

    buffer.WriteCompleted(10);
    REQUIRE(buffer.GetRemainingSpace() == 0);

    buffer.EnsureFreeSpace();
    CHECK(buffer.GetBufferSize() == 15);
    CHECK(buffer.GetActiveSize() == 10);
}

TEST_CASE("Reset rewinds the buffer without touching its storage", "[MessageBuffer]")
{
    MessageBuffer buffer(16);
    uint8 const data[] = { 1, 2, 3, 4 };
    buffer.Write(data, sizeof(data));

    buffer.Reset();

    CHECK(buffer.GetActiveSize() == 0);
    CHECK(buffer.GetBufferSize() == 16);
    CHECK(buffer.GetBasePointer()[0] == 1);
}

TEST_CASE("Resize changes the storage size", "[MessageBuffer]")
{
    MessageBuffer buffer(16);

    buffer.Resize(32);
    CHECK(buffer.GetBufferSize() == 32);
    CHECK(buffer.GetRemainingSpace() == 32);
}

TEST_CASE("MessageBuffer can be copied", "[MessageBuffer]")
{
    MessageBuffer buffer(16);
    uint8 const data[] = { 1, 2, 3, 4 };
    buffer.Write(data, sizeof(data));

    SECTION("by construction")
    {
        MessageBuffer copy(buffer);
        CHECK(copy.GetActiveSize() == 4);
        CHECK(copy.GetBufferSize() == 16);
        CHECK(std::equal(data, data + 4, copy.GetReadPointer()));
        CHECK(copy.GetBasePointer() != buffer.GetBasePointer());
    }

    SECTION("by assignment")
    {
        MessageBuffer copy(1);
        copy = buffer;
        CHECK(copy.GetActiveSize() == 4);
        CHECK(copy.GetBufferSize() == 16);
    }
}

TEST_CASE("Moving a MessageBuffer empties the source", "[MessageBuffer]")
{
    MessageBuffer buffer(16);
    uint8 const data[] = { 1, 2, 3, 4 };
    buffer.Write(data, sizeof(data));

    MessageBuffer moved(std::move(buffer));

    CHECK(moved.GetActiveSize() == 4);
    CHECK(moved.GetBufferSize() == 16);
    CHECK(buffer.GetActiveSize() == 0);
}

TEST_CASE("Move extracts the underlying storage", "[MessageBuffer]")
{
    MessageBuffer buffer(4);
    uint8 const data[] = { 1, 2, 3, 4 };
    buffer.Write(data, sizeof(data));

    std::vector<uint8> const storage = buffer.Move();

    CHECK(storage == std::vector<uint8>{ 1, 2, 3, 4 });
    CHECK(buffer.GetActiveSize() == 0);
}
