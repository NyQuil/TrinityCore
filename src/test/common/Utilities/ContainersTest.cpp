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

#include "Containers.h"
#include <catch2/catch.hpp>
#include <map>
#include <set>

TEST_CASE("RandomResizeList shrinks a list to the wanted size", "[Containers]")
{
    std::list<int> list = { 1, 2, 3, 4, 5 };

    Trinity::Containers::RandomResizeList(list, 3);

    REQUIRE(list.size() == 3);
    for (int value : list)
        CHECK(value >= 1);

    // remaining elements keep their relative order and are unique
    std::set<int> const unique(list.begin(), list.end());
    CHECK(unique.size() == list.size());
    CHECK(std::is_sorted(list.begin(), list.end()));
}

TEST_CASE("RandomResizeList keeps lists that are already small enough", "[Containers]")
{
    std::list<int> list = { 1, 2, 3 };

    Trinity::Containers::RandomResizeList(list, 5);
    CHECK(list.size() == 3);

    Trinity::Containers::RandomResizeList(list, 3);
    CHECK(list.size() == 3);
}

TEST_CASE("RandomResizeList with a predicate filters before resizing", "[Containers]")
{
    std::list<int> list = { 1, 2, 3, 4, 5, 6 };
    auto isEven = [](int value) { return value % 2 == 0; };

    SECTION("size 0 keeps every matching element")
    {
        Trinity::Containers::RandomResizeList(list, isEven, 0);
        CHECK(list == std::list<int>{ 2, 4, 6 });
    }

    SECTION("a non zero size also shrinks the filtered list")
    {
        Trinity::Containers::RandomResizeList(list, isEven, 2);
        REQUIRE(list.size() == 2);
        for (int value : list)
            CHECK(value % 2 == 0);
    }
}

TEST_CASE("SelectRandomContainerElement returns an element of the container", "[Containers]")
{
    std::vector<int> const values = { 10, 20, 30 };

    for (int i = 0; i < 25; ++i)
    {
        int const selected = Trinity::Containers::SelectRandomContainerElement(values);
        CHECK(std::find(values.begin(), values.end(), selected) != values.end());
    }

    std::vector<int> const single = { 42 };
    CHECK(Trinity::Containers::SelectRandomContainerElement(single) == 42);
}

TEST_CASE("SelectRandomWeightedContainerElement respects zero weights", "[Containers]")
{
    std::vector<int> const values = { 1, 2, 3 };

    SECTION("with explicit weights")
    {
        std::vector<double> const weights = { 0.0, 1.0, 0.0 };
        for (int i = 0; i < 25; ++i)
            CHECK(*Trinity::Containers::SelectRandomWeightedContainerElement(values, weights) == 2);
    }

    SECTION("with a weight extractor")
    {
        auto weightOfThreeOnly = [](int value) { return value == 3 ? 1.0 : 0.0; };
        for (int i = 0; i < 25; ++i)
            CHECK(*Trinity::Containers::SelectRandomWeightedContainerElement(values, weightOfThreeOnly) == 3);
    }

    SECTION("all weights zero falls back to an equal distribution")
    {
        auto noWeight = [](int /*value*/) { return 0.0; };
        int const selected = *Trinity::Containers::SelectRandomWeightedContainerElement(values, noWeight);
        CHECK(std::find(values.begin(), values.end(), selected) != values.end());
    }
}

TEST_CASE("RandomShuffle keeps all elements", "[Containers]")
{
    std::vector<int> values = { 1, 2, 3, 4, 5, 6, 7, 8 };

    Trinity::Containers::RandomShuffle(values);

    REQUIRE(values.size() == 8);
    std::sort(values.begin(), values.end());
    CHECK(values == std::vector<int>{ 1, 2, 3, 4, 5, 6, 7, 8 });
}

TEST_CASE("Intersects detects common elements of sorted ranges", "[Containers]")
{
    std::vector<int> const left = { 1, 3, 5, 7 };

    SECTION("with a common element")
    {
        std::vector<int> const right = { 4, 5, 6 };
        CHECK(Trinity::Containers::Intersects(left.begin(), left.end(), right.begin(), right.end()));
    }

    SECTION("without a common element")
    {
        std::vector<int> const right = { 2, 4, 6 };
        CHECK_FALSE(Trinity::Containers::Intersects(left.begin(), left.end(), right.begin(), right.end()));
    }

    SECTION("empty ranges never intersect")
    {
        std::vector<int> const empty;
        CHECK_FALSE(Trinity::Containers::Intersects(left.begin(), left.end(), empty.begin(), empty.end()));
        CHECK_FALSE(Trinity::Containers::Intersects(empty.begin(), empty.end(), left.begin(), left.end()));
    }

    SECTION("works across different container types")
    {
        std::set<int> const right = { 7, 9 };
        CHECK(Trinity::Containers::Intersects(left.begin(), left.end(), right.begin(), right.end()));
    }
}

TEST_CASE("MultimapErasePair only erases matching key value pairs", "[Containers]")
{
    std::multimap<int, int> multimap;
    multimap.insert({ 1, 100 });
    multimap.insert({ 1, 200 });
    multimap.insert({ 1, 100 });
    multimap.insert({ 2, 100 });

    Trinity::Containers::MultimapErasePair(multimap, 1, 100);

    REQUIRE(multimap.size() == 2);
    CHECK(multimap.count(1) == 1);
    CHECK(multimap.find(1)->second == 200);
    CHECK(multimap.count(2) == 1);
}

TEST_CASE("MultimapErasePair ignores unknown keys and values", "[Containers]")
{
    std::multimap<int, int> multimap;
    multimap.insert({ 1, 100 });

    Trinity::Containers::MultimapErasePair(multimap, 2, 100);
    Trinity::Containers::MultimapErasePair(multimap, 1, 999);

    CHECK(multimap.size() == 1);
}
