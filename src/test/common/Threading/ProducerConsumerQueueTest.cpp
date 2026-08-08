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

#include "ProducerConsumerQueue.h"
#include "Define.h"
#include <catch2/catch.hpp>
#include <thread>
#include <vector>

TEST_CASE("A new ProducerConsumerQueue is empty", "[ProducerConsumerQueue]")
{
    ProducerConsumerQueue<int> queue;

    CHECK(queue.Empty());

    int value = 0;
    CHECK_FALSE(queue.Pop(value));
}

TEST_CASE("ProducerConsumerQueue is a fifo queue", "[ProducerConsumerQueue]")
{
    ProducerConsumerQueue<int> queue;
    queue.Push(1);
    queue.Push(2);

    REQUIRE_FALSE(queue.Empty());

    int value = 0;
    REQUIRE(queue.Pop(value));
    CHECK(value == 1);
    REQUIRE(queue.Pop(value));
    CHECK(value == 2);
    CHECK(queue.Empty());
}

TEST_CASE("Pop fails on a cancelled queue", "[ProducerConsumerQueue]")
{
    ProducerConsumerQueue<int> queue;
    queue.Push(1);

    queue.Cancel();

    CHECK(queue.Empty());

    int value = 0;
    CHECK_FALSE(queue.Pop(value));
}

TEST_CASE("Cancel deletes queued pointers", "[ProducerConsumerQueue]")
{
    struct Tracked
    {
        explicit Tracked(bool* deleted) : Deleted(deleted) { }
        ~Tracked() { *Deleted = true; }

        bool* Deleted;
    };

    bool deleted = false;
    {
        ProducerConsumerQueue<Tracked*> queue;
        queue.Push(new Tracked(&deleted));
        queue.Cancel();
    }

    CHECK(deleted);
}

TEST_CASE("WaitAndPop blocks until an item is pushed", "[ProducerConsumerQueue]")
{
    ProducerConsumerQueue<int> queue;

    int value = 0;
    std::thread consumer([&queue, &value]() { queue.WaitAndPop(value); });

    queue.Push(42);
    consumer.join();

    CHECK(value == 42);
    CHECK(queue.Empty());
}

TEST_CASE("WaitAndPop returns when the queue is cancelled", "[ProducerConsumerQueue]")
{
    ProducerConsumerQueue<int> queue;

    int value = -1;
    std::thread consumer([&queue, &value]() { queue.WaitAndPop(value); });

    queue.Cancel();
    consumer.join();

    CHECK(value == -1);
}

TEST_CASE("ProducerConsumerQueue handles concurrent producers", "[ProducerConsumerQueue]")
{
    ProducerConsumerQueue<int> queue;
    uint32 const threadCount = 4;
    uint32 const itemsPerThread = 250;

    std::vector<std::thread> producers;
    for (uint32 i = 0; i < threadCount; ++i)
    {
        producers.emplace_back([&queue, itemsPerThread]()
        {
            for (uint32 item = 0; item < itemsPerThread; ++item)
                queue.Push(1);
        });
    }

    for (std::thread& producer : producers)
        producer.join();

    uint32 count = 0;
    int value = 0;
    while (queue.Pop(value))
        count += value;

    CHECK(count == threadCount * itemsPerThread);
}
