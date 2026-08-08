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

#include "LockedQueue.h"
#include "Define.h"
#include <catch2/catch.hpp>
#include <thread>
#include <vector>

TEST_CASE("A new LockedQueue is empty and not cancelled", "[LockedQueue]")
{
    LockedQueue<int> queue;

    CHECK(queue.empty());
    CHECK_FALSE(queue.cancelled());

    int value = 0;
    CHECK_FALSE(queue.next(value));
}

TEST_CASE("LockedQueue is a fifo queue", "[LockedQueue]")
{
    LockedQueue<int> queue;
    queue.add(1);
    queue.add(2);

    REQUIRE_FALSE(queue.empty());

    int value = 0;
    REQUIRE(queue.next(value));
    CHECK(value == 1);
    REQUIRE(queue.next(value));
    CHECK(value == 2);
    CHECK(queue.empty());
}

TEST_CASE("readd puts items in front of the queue", "[LockedQueue]")
{
    LockedQueue<int> queue;
    queue.add(3);

    std::vector<int> const front = { 1, 2 };
    queue.readd(front.begin(), front.end());

    int value = 0;
    REQUIRE(queue.next(value));
    CHECK(value == 1);
    REQUIRE(queue.next(value));
    CHECK(value == 2);
    REQUIRE(queue.next(value));
    CHECK(value == 3);
}

TEST_CASE("next with a checker only pops accepted items", "[LockedQueue]")
{
    struct Checker
    {
        bool Accept = false;
        bool Process(int /*value*/) { return Accept; }
    };

    LockedQueue<int> queue;
    queue.add(1);

    Checker checker;
    int value = 0;

    CHECK_FALSE(queue.next(value, checker));
    CHECK_FALSE(queue.empty());

    checker.Accept = true;
    REQUIRE(queue.next(value, checker));
    CHECK(value == 1);
    CHECK(queue.empty());
}

TEST_CASE("peek returns the front item without removing it", "[LockedQueue]")
{
    LockedQueue<int> queue;
    queue.add(7);

    CHECK(queue.peek(true) == 7);
    CHECK_FALSE(queue.empty());

    queue.pop_front();
    CHECK(queue.empty());
}

TEST_CASE("cancel marks the queue as cancelled", "[LockedQueue]")
{
    LockedQueue<int> queue;
    queue.cancel();

    CHECK(queue.cancelled());

    // cancelling does not drop items
    queue.add(1);
    int value = 0;
    CHECK(queue.next(value));
}

TEST_CASE("LockedQueue serializes concurrent producers", "[LockedQueue]")
{
    LockedQueue<int> queue;
    uint32 const threadCount = 4;
    uint32 const itemsPerThread = 250;

    std::vector<std::thread> producers;
    for (uint32 i = 0; i < threadCount; ++i)
    {
        producers.emplace_back([&queue, itemsPerThread]()
        {
            for (uint32 item = 0; item < itemsPerThread; ++item)
                queue.add(1);
        });
    }

    for (std::thread& producer : producers)
        producer.join();

    uint32 count = 0;
    int value = 0;
    while (queue.next(value))
        count += value;

    CHECK(count == threadCount * itemsPerThread);
}
