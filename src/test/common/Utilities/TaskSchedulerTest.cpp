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

#include "TaskScheduler.h"
#include <catch2/catch.hpp>
#include <chrono>

using namespace std::chrono;

TEST_CASE("Scheduled tasks are invoked when their time is reached", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    uint32 invocations = 0;

    scheduler.Schedule(milliseconds(1000), [&invocations](TaskContext /*context*/)
    {
        ++invocations;
    });

    scheduler.Update(milliseconds(999));
    CHECK(invocations == 0);

    scheduler.Update(milliseconds(1));
    CHECK(invocations == 1);

    // the task is consumed and never invoked again
    scheduler.Update(milliseconds(5000));
    CHECK(invocations == 1);
}

TEST_CASE("Tasks are invoked in chronological order", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    std::vector<int> order;

    scheduler.Schedule(milliseconds(200), [&order](TaskContext /*context*/) { order.push_back(2); });
    scheduler.Schedule(milliseconds(100), [&order](TaskContext /*context*/) { order.push_back(1); });
    scheduler.Schedule(milliseconds(300), [&order](TaskContext /*context*/) { order.push_back(3); });

    scheduler.Update(milliseconds(300));
    CHECK(order == std::vector<int>{ 1, 2, 3 });
}

TEST_CASE("Update accepts a millisecond amount", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    bool invoked = false;

    scheduler.Schedule(milliseconds(100), [&invoked](TaskContext /*context*/) { invoked = true; });
    scheduler.Update(size_t(100));

    CHECK(invoked);
}

TEST_CASE("Async tasks run on the next update", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    uint32 invocations = 0;

    scheduler.Async([&invocations]() { ++invocations; });
    CHECK(invocations == 0);

    scheduler.Update(milliseconds(0));
    CHECK(invocations == 1);

    scheduler.Update(milliseconds(0));
    CHECK(invocations == 1);
}

TEST_CASE("The update callback is invoked after dispatching", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    bool taskInvoked = false;
    bool callbackInvoked = false;

    scheduler.Schedule(milliseconds(100), [&taskInvoked](TaskContext /*context*/) { taskInvoked = true; });
    scheduler.Update(milliseconds(100), [&]()
    {
        CHECK(taskInvoked);
        callbackInvoked = true;
    });

    CHECK(callbackInvoked);
}

TEST_CASE("CancelAll removes every task", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    uint32 invocations = 0;

    scheduler.Schedule(milliseconds(100), [&invocations](TaskContext /*context*/) { ++invocations; });
    scheduler.Async([&invocations]() { ++invocations; });

    scheduler.CancelAll();
    scheduler.Update(milliseconds(1000));

    CHECK(invocations == 0);
}

TEST_CASE("Task groups can be cancelled selectively", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    uint32 groupOneInvocations = 0;
    uint32 groupTwoInvocations = 0;

    scheduler.Schedule(milliseconds(100), 1, [&](TaskContext /*context*/) { ++groupOneInvocations; });
    scheduler.Schedule(milliseconds(100), 2, [&](TaskContext /*context*/) { ++groupTwoInvocations; });

    SECTION("a single group")
    {
        scheduler.CancelGroup(1);
        scheduler.Update(milliseconds(100));

        CHECK(groupOneInvocations == 0);
        CHECK(groupTwoInvocations == 1);
    }

    SECTION("multiple groups at once")
    {
        scheduler.CancelGroupsOf({ 1, 2 });
        scheduler.Update(milliseconds(100));

        CHECK(groupOneInvocations == 0);
        CHECK(groupTwoInvocations == 0);
    }
}

TEST_CASE("Tasks can be delayed", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    uint32 delayedInvocations = 0;
    uint32 untouchedInvocations = 0;

    scheduler.Schedule(milliseconds(100), 1, [&](TaskContext /*context*/) { ++delayedInvocations; });
    scheduler.Schedule(milliseconds(100), 2, [&](TaskContext /*context*/) { ++untouchedInvocations; });

    SECTION("all at once")
    {
        scheduler.DelayAll(milliseconds(100));
        scheduler.Update(milliseconds(100));
        CHECK(delayedInvocations == 0);
        CHECK(untouchedInvocations == 0);

        scheduler.Update(milliseconds(100));
        CHECK(delayedInvocations == 1);
        CHECK(untouchedInvocations == 1);
    }

    SECTION("by group")
    {
        scheduler.DelayGroup(1, milliseconds(100));
        scheduler.Update(milliseconds(100));
        CHECK(delayedInvocations == 0);
        CHECK(untouchedInvocations == 1);

        scheduler.Update(milliseconds(100));
        CHECK(delayedInvocations == 1);
    }
}

TEST_CASE("Tasks can be rescheduled", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    uint32 invocations = 0;
    uint32 otherInvocations = 0;

    scheduler.Schedule(milliseconds(100), 1, [&](TaskContext /*context*/) { ++invocations; });
    scheduler.Schedule(milliseconds(100), 2, [&](TaskContext /*context*/) { ++otherInvocations; });

    SECTION("all at once")
    {
        scheduler.Update(milliseconds(50));
        scheduler.RescheduleAll(milliseconds(100));

        scheduler.Update(milliseconds(50));
        CHECK(invocations == 0);
        CHECK(otherInvocations == 0);

        scheduler.Update(milliseconds(50));
        CHECK(invocations == 1);
        CHECK(otherInvocations == 1);
    }

    SECTION("by group")
    {
        scheduler.Update(milliseconds(50));
        scheduler.RescheduleGroup(1, milliseconds(100));

        scheduler.Update(milliseconds(50));
        CHECK(invocations == 0);
        CHECK(otherInvocations == 1);

        scheduler.Update(milliseconds(50));
        CHECK(invocations == 1);
    }
}

TEST_CASE("A validator can suppress the dispatching of tasks", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    uint32 invocations = 0;
    bool allowed = false;

    scheduler.SetValidator([&allowed]() { return allowed; });
    scheduler.Schedule(milliseconds(100), [&invocations](TaskContext /*context*/) { ++invocations; });

    scheduler.Update(milliseconds(100));
    CHECK(invocations == 0);

    allowed = true;
    scheduler.Update(milliseconds(0));
    CHECK(invocations == 1);

    scheduler.ClearValidator();
    scheduler.Schedule(milliseconds(100), [&invocations](TaskContext /*context*/) { ++invocations; });
    scheduler.Update(milliseconds(100));
    CHECK(invocations == 2);
}

TEST_CASE("A task context can repeat its task", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    uint32 invocations = 0;

    scheduler.Schedule(milliseconds(100), [&invocations](TaskContext context)
    {
        ++invocations;
        if (invocations < 3)
            context.Repeat();
    });

    scheduler.Update(milliseconds(100));
    CHECK(invocations == 1);

    scheduler.Update(milliseconds(100));
    CHECK(invocations == 2);

    scheduler.Update(milliseconds(100));
    CHECK(invocations == 3);

    // the task did not repeat itself the last time
    scheduler.Update(milliseconds(1000));
    CHECK(invocations == 3);
}

TEST_CASE("A repeated task counts its repetitions", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    std::vector<uint32> counters;

    scheduler.Schedule(milliseconds(100), [&counters](TaskContext context)
    {
        counters.push_back(context.GetRepeatCounter());
        if (counters.size() < 3)
            context.Repeat(milliseconds(100));
    });

    scheduler.Update(milliseconds(300));

    CHECK(counters == std::vector<uint32>{ 0, 1, 2 });
}

TEST_CASE("A task context exposes its group", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    bool invoked = false;

    scheduler.Schedule(milliseconds(100), 5, [&invoked](TaskContext context)
    {
        invoked = true;
        CHECK(context.IsInGroup(5));
        CHECK_FALSE(context.IsInGroup(6));

        context.SetGroup(6);
        CHECK(context.IsInGroup(6));

        context.ClearGroup();
        CHECK_FALSE(context.IsInGroup(6));

        CHECK_FALSE(context.IsExpired());
    });

    scheduler.Update(milliseconds(100));
    CHECK(invoked);
}

TEST_CASE("A task context can schedule new tasks", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    uint32 invocations = 0;

    scheduler.Schedule(milliseconds(100), [&invocations](TaskContext context)
    {
        context.Schedule(milliseconds(100), [&invocations](TaskContext /*context*/)
        {
            ++invocations;
        });
    });

    scheduler.Update(milliseconds(100));
    CHECK(invocations == 0);

    scheduler.Update(milliseconds(100));
    CHECK(invocations == 1);
}

TEST_CASE("Tasks scheduled with a random duration stay within bounds", "[TaskScheduler]")
{
    TaskScheduler scheduler;
    uint32 invocations = 0;

    scheduler.Schedule(milliseconds(100), milliseconds(200), [&invocations](TaskContext /*context*/)
    {
        ++invocations;
    });

    scheduler.Update(milliseconds(99));
    CHECK(invocations == 0);

    scheduler.Update(milliseconds(101));
    CHECK(invocations == 1);
}
