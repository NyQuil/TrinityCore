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

#include "EventProcessor.h"
#include <catch2/catch.hpp>
#include <memory>

namespace
{
    struct EventStats
    {
        uint32 Executed = 0;
        uint32 Aborted = 0;
        bool Deleted = false;
    };

    class CountingEvent : public BasicEvent
    {
    public:
        explicit CountingEvent(EventStats* stats, bool deletable = true)
            : _stats(stats), _deletable(deletable) { }

        ~CountingEvent() { _stats->Deleted = true; }

        bool Execute(uint64 /*execTime*/, uint32 /*diff*/) override
        {
            ++_stats->Executed;
            return true;
        }

        bool IsDeletable() const override { return _deletable; }

        void Abort(uint64 /*execTime*/) override { ++_stats->Aborted; }

    private:
        EventStats* _stats;
        bool _deletable;
    };

    // An event that reschedules itself by returning false from Execute
    class RepeatingEvent : public BasicEvent
    {
    public:
        RepeatingEvent(EventProcessor* processor, EventStats* stats, uint32 delay)
            : _processor(processor), _stats(stats), _delay(delay) { }

        bool Execute(uint64 execTime, uint32 /*diff*/) override
        {
            ++_stats->Executed;
            _processor->AddEvent(this, execTime + _delay, false);
            return false;
        }

    private:
        EventProcessor* _processor;
        EventStats* _stats;
        uint32 _delay;
    };
}

TEST_CASE("CalculateTime offsets the internal time", "[EventProcessor]")
{
    EventProcessor processor;

    CHECK(processor.CalculateTime(0) == 0);
    CHECK(processor.CalculateTime(500) == 500);

    processor.Update(1000);
    CHECK(processor.CalculateTime(500) == 1500);
}

TEST_CASE("Events execute when their time is reached", "[EventProcessor]")
{
    EventProcessor processor;
    EventStats stats;
    processor.AddEvent(new CountingEvent(&stats), processor.CalculateTime(1000));

    processor.Update(999);
    CHECK(stats.Executed == 0);

    processor.Update(1);
    CHECK(stats.Executed == 1);
    CHECK(stats.Deleted);

    // the event is gone, further updates do not execute it again
    processor.Update(1000);
    CHECK(stats.Executed == 1);
}

TEST_CASE("Events can reschedule themselves", "[EventProcessor]")
{
    EventProcessor processor;
    EventStats stats;
    processor.AddEvent(new RepeatingEvent(&processor, &stats, 1000), processor.CalculateTime(1000));

    processor.Update(1000);
    CHECK(stats.Executed == 1);

    processor.Update(1000);
    CHECK(stats.Executed == 2);
    CHECK_FALSE(stats.Deleted);

    processor.KillAllEvents(true);
}

TEST_CASE("Aborted events do not execute", "[EventProcessor]")
{
    EventProcessor processor;
    EventStats stats;
    BasicEvent* event = new CountingEvent(&stats);
    processor.AddEvent(event, processor.CalculateTime(1000));

    event->ScheduleAbort();
    processor.Update(1000);

    CHECK(stats.Executed == 0);
    CHECK(stats.Aborted == 1);
    CHECK(stats.Deleted);
}

TEST_CASE("KillAllEvents aborts pending events", "[EventProcessor]")
{
    SECTION("forced")
    {
        EventProcessor processor;
        EventStats stats;
        processor.AddEvent(new CountingEvent(&stats), processor.CalculateTime(1000));

        processor.KillAllEvents(true);

        CHECK(stats.Aborted == 1);
        CHECK(stats.Executed == 0);
        CHECK(stats.Deleted);

        processor.Update(1000);
        CHECK(stats.Executed == 0);
    }

    SECTION("not forced keeps non deletable events")
    {
        EventProcessor processor;
        EventStats stats;
        processor.AddEvent(new CountingEvent(&stats, false), processor.CalculateTime(1000));

        processor.KillAllEvents(false);

        CHECK(stats.Aborted == 1);
        CHECK_FALSE(stats.Deleted);

        // the event is destroyed once the processor is forced to drop it
        processor.KillAllEvents(true);
        CHECK(stats.Deleted);
    }
}

TEST_CASE("Events of a processor execute in chronological order", "[EventProcessor]")
{
    EventProcessor processor;
    EventStats first;
    EventStats second;

    processor.AddEvent(new CountingEvent(&second), processor.CalculateTime(2000));
    processor.AddEvent(new CountingEvent(&first), processor.CalculateTime(1000));

    processor.Update(1000);
    CHECK(first.Executed == 1);
    CHECK(second.Executed == 0);

    processor.Update(1000);
    CHECK(second.Executed == 1);
}
