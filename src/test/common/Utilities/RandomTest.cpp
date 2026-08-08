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

#include "Random.h"
#include <catch2/catch.hpp>
#include <set>

static uint32 const Iterations = 200;

TEST_CASE("irand stays within its bounds", "[Random]")
{
    for (uint32 i = 0; i < Iterations; ++i)
    {
        int32 const value = irand(-10, 10);
        CHECK(value >= -10);
        CHECK(value <= 10);
    }

    CHECK(irand(5, 5) == 5);
}

TEST_CASE("urand stays within its bounds", "[Random]")
{
    for (uint32 i = 0; i < Iterations; ++i)
    {
        uint32 const value = urand(1, 6);
        CHECK(value >= 1);
        CHECK(value <= 6);
    }

    CHECK(urand(7, 7) == 7);
}

TEST_CASE("urandms converts its bounds from seconds to milliseconds", "[Random]")
{
    for (uint32 i = 0; i < Iterations; ++i)
    {
        uint32 const value = urandms(1, 3);
        CHECK(value >= 1000);
        CHECK(value <= 3000);
    }
}

TEST_CASE("randtime stays within its bounds", "[Random]")
{
    Milliseconds const min(100);
    Milliseconds const max(200);

    for (uint32 i = 0; i < Iterations; ++i)
    {
        Milliseconds const value = randtime(min, max);
        CHECK(value >= min);
        CHECK(value <= max);
    }
}

TEST_CASE("frand stays within its bounds", "[Random]")
{
    for (uint32 i = 0; i < Iterations; ++i)
    {
        float const value = frand(-1.0f, 1.0f);
        CHECK(value >= -1.0f);
        CHECK(value <= 1.0f);
    }
}

TEST_CASE("rand_norm returns a value in [0, 1)", "[Random]")
{
    for (uint32 i = 0; i < Iterations; ++i)
    {
        double const value = rand_norm();
        CHECK(value >= 0.0);
        CHECK(value < 1.0);
    }
}

TEST_CASE("rand_chance returns a percentage", "[Random]")
{
    for (uint32 i = 0; i < Iterations; ++i)
    {
        double const value = rand_chance();
        CHECK(value >= 0.0);
        CHECK(value < 100.0);
    }
}

TEST_CASE("roll_chance always succeeds or fails for extreme chances", "[Random]")
{
    for (uint32 i = 0; i < Iterations; ++i)
    {
        CHECK(roll_chance_f(100.0f));
        CHECK_FALSE(roll_chance_f(0.0f));
        CHECK(roll_chance_i(100));
        CHECK_FALSE(roll_chance_i(0));
    }
}

TEST_CASE("rand32 does not return the same value over and over", "[Random]")
{
    std::set<uint32> values;
    for (uint32 i = 0; i < Iterations; ++i)
        values.insert(rand32());

    CHECK(values.size() > 1);
}

TEST_CASE("SFMTEngine satisfies the random number engine concept", "[Random]")
{
    CHECK(SFMTEngine::min() == std::numeric_limits<uint32>::min());
    CHECK(SFMTEngine::max() == std::numeric_limits<uint32>::max());

    SFMTEngine& engine = SFMTEngine::Instance();
    std::uniform_int_distribution<uint32> distribution(1, 6);
    for (uint32 i = 0; i < Iterations; ++i)
    {
        uint32 const value = distribution(engine);
        CHECK(value >= 1);
        CHECK(value <= 6);
    }
}
