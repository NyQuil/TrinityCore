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

#include "EventMap.h"
#include <catch2/catch.hpp>
#include <limits>

namespace
{
    enum TestEvents
    {
        EVENT_FIRST     = 1,
        EVENT_SECOND    = 2,
        EVENT_THIRD     = 3
    };
}

TEST_CASE("A new EventMap is empty", "[EventMap]")
{
    EventMap events;

    CHECK(events.Empty());
    CHECK(events.GetTimer() == 0);
    CHECK(events.GetPhaseMask() == 0);
    CHECK(events.GetNextEventTime() == 0);
    CHECK(events.ExecuteEvent() == 0);
}

TEST_CASE("Events execute once their time has come", "[EventMap]")
{
    EventMap events;
    events.ScheduleEvent(EVENT_FIRST, 1000u);

    REQUIRE_FALSE(events.Empty());
    CHECK(events.GetNextEventTime() == 1000);

    events.Update(999);
    CHECK(events.GetTimer() == 999);
    CHECK(events.ExecuteEvent() == 0);

    events.Update(1);
    CHECK(events.ExecuteEvent() == EVENT_FIRST);
    CHECK(events.Empty());
    CHECK(events.ExecuteEvent() == 0);
}

TEST_CASE("Events execute in chronological order", "[EventMap]")
{
    EventMap events;
    events.ScheduleEvent(EVENT_SECOND, 2000u);
    events.ScheduleEvent(EVENT_FIRST, 1000u);
    events.ScheduleEvent(EVENT_THIRD, 3000u);

    events.Update(3000);
    CHECK(events.ExecuteEvent() == EVENT_FIRST);
    CHECK(events.ExecuteEvent() == EVENT_SECOND);
    CHECK(events.ExecuteEvent() == EVENT_THIRD);
    CHECK(events.Empty());
}

TEST_CASE("Events can be scheduled with a std::chrono duration", "[EventMap]")
{
    EventMap events;
    events.ScheduleEvent(EVENT_FIRST, Milliseconds(1500));

    CHECK(events.GetNextEventTime() == 1500);
}

TEST_CASE("EventMap reports the time of scheduled events", "[EventMap]")
{
    EventMap events;
    events.ScheduleEvent(EVENT_FIRST, 1000u);
    events.Update(400);

    CHECK(events.GetNextEventTime(EVENT_FIRST) == 1000);
    CHECK(events.GetTimeUntilEvent(EVENT_FIRST) == 600);

    CHECK(events.GetNextEventTime(EVENT_SECOND) == 0);
    CHECK(events.GetTimeUntilEvent(EVENT_SECOND) == std::numeric_limits<uint32>::max());
}

TEST_CASE("Rescheduling an event replaces the previous occurrence", "[EventMap]")
{
    EventMap events;
    events.ScheduleEvent(EVENT_FIRST, 1000u);
    events.RescheduleEvent(EVENT_FIRST, 5000u);

    CHECK(events.GetNextEventTime(EVENT_FIRST) == 5000);

    events.Update(1000);
    CHECK(events.ExecuteEvent() == 0);
    events.Update(4000);
    CHECK(events.ExecuteEvent() == EVENT_FIRST);
}

TEST_CASE("Repeat reschedules the most recently executed event", "[EventMap]")
{
    EventMap events;
    events.ScheduleEvent(EVENT_FIRST, 1000u);

    events.Update(1000);
    REQUIRE(events.ExecuteEvent() == EVENT_FIRST);
    REQUIRE(events.Empty());

    events.Repeat(500u);
    REQUIRE_FALSE(events.Empty());
    CHECK(events.GetNextEventTime(EVENT_FIRST) == 1500);

    events.Update(500);
    CHECK(events.ExecuteEvent() == EVENT_FIRST);
}

TEST_CASE("Repeat with a random duration stays within bounds", "[EventMap]")
{
    EventMap events;
    events.ScheduleEvent(EVENT_FIRST, 1000u);
    events.Update(1000);
    REQUIRE(events.ExecuteEvent() == EVENT_FIRST);

    events.Repeat(100u, 200u);
    uint32 const nextTime = events.GetNextEventTime(EVENT_FIRST);
    CHECK(nextTime >= 1100);
    CHECK(nextTime <= 1200);
}

TEST_CASE("Cancelling events removes them", "[EventMap]")
{
    EventMap events;
    events.ScheduleEvent(EVENT_FIRST, 1000u);
    events.ScheduleEvent(EVENT_FIRST, 2000u);
    events.ScheduleEvent(EVENT_SECOND, 1000u);

    events.CancelEvent(EVENT_FIRST);
    CHECK(events.GetNextEventTime(EVENT_FIRST) == 0);

    events.Update(2000);
    CHECK(events.ExecuteEvent() == EVENT_SECOND);
    CHECK(events.Empty());
}

TEST_CASE("Reset clears events, timer and phase", "[EventMap]")
{
    EventMap events;
    events.SetPhase(1);
    events.ScheduleEvent(EVENT_FIRST, 1000u);
    events.Update(500);

    events.Reset();

    CHECK(events.Empty());
    CHECK(events.GetTimer() == 0);
    CHECK(events.GetPhaseMask() == 0);
}

TEST_CASE("Event groups can be delayed and cancelled", "[EventMap]")
{
    uint32 const groupOne = 1;
    uint32 const groupTwo = 2;

    SECTION("delaying a group only moves events of that group")
    {
        EventMap events;
        events.ScheduleEvent(EVENT_FIRST, 1000u, groupOne);
        events.ScheduleEvent(EVENT_SECOND, 1000u, groupTwo);

        events.DelayEvents(500u, groupOne);

        CHECK(events.GetNextEventTime(EVENT_FIRST) == 1500);
        CHECK(events.GetNextEventTime(EVENT_SECOND) == 1000);
    }

    SECTION("cancelling a group only removes events of that group")
    {
        EventMap events;
        events.ScheduleEvent(EVENT_FIRST, 1000u, groupOne);
        events.ScheduleEvent(EVENT_SECOND, 1000u, groupTwo);

        events.CancelEventGroup(groupOne);

        CHECK(events.GetNextEventTime(EVENT_FIRST) == 0);
        CHECK(events.GetNextEventTime(EVENT_SECOND) == 1000);
    }

    SECTION("invalid groups are ignored")
    {
        EventMap events;
        events.ScheduleEvent(EVENT_FIRST, 1000u, groupOne);

        events.CancelEventGroup(0);
        events.CancelEventGroup(9);
        events.DelayEvents(500u, 0);

        CHECK(events.GetNextEventTime(EVENT_FIRST) == 1000);
    }
}

TEST_CASE("DelayEvents rewinds the internal timer", "[EventMap]")
{
    EventMap events;
    events.ScheduleEvent(EVENT_FIRST, 1000u);
    events.Update(1000);

    events.DelayEvents(400u);
    CHECK(events.GetTimer() == 600);
    CHECK(events.ExecuteEvent() == 0);

    // a delay greater than the timer resets it
    events.DelayEvents(10000u);
    CHECK(events.GetTimer() == 0);
}

TEST_CASE("Phases can be set, added and removed", "[EventMap]")
{
    EventMap events;

    events.SetPhase(1);
    CHECK(events.GetPhaseMask() == 1);
    CHECK(events.IsInPhase(1));
    CHECK_FALSE(events.IsInPhase(2));

    events.AddPhase(3);
    CHECK(events.GetPhaseMask() == 0x5);
    CHECK(events.IsInPhase(3));

    events.RemovePhase(1);
    CHECK(events.GetPhaseMask() == 0x4);
    CHECK_FALSE(events.IsInPhase(1));

    // phase 0 always matches, out of range phases never do
    CHECK(events.IsInPhase(0));
    CHECK_FALSE(events.IsInPhase(9));

    // setting phase 0 resets the mask
    events.SetPhase(0);
    CHECK(events.GetPhaseMask() == 0);

    // out of range phases are ignored
    events.SetPhase(9);
    events.AddPhase(9);
    CHECK(events.GetPhaseMask() == 0);
}

TEST_CASE("Events only execute in their phase", "[EventMap]")
{
    EventMap events;
    events.SetPhase(1);
    events.ScheduleEvent(EVENT_FIRST, 1000u, 0, 1);
    events.ScheduleEvent(EVENT_SECOND, 1000u, 0, 2);
    events.ScheduleEvent(EVENT_THIRD, 1000u);

    events.Update(1000);

    CHECK(events.ExecuteEvent() == EVENT_FIRST);
    // the event of the inactive phase is dropped, the phaseless one still executes
    CHECK(events.ExecuteEvent() == EVENT_THIRD);
    CHECK(events.Empty());
}
