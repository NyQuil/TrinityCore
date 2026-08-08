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

#include "Util.h"
#include "Common.h"
#include <catch2/catch.hpp>

TEST_CASE("Tokenizer splits strings on the separator", "[Util][Tokenizer]")
{
    Tokenizer tokens("alpha beta gamma", ' ');
    REQUIRE(tokens.size() == 3);
    CHECK(std::string(tokens[0]) == "alpha");
    CHECK(std::string(tokens[1]) == "beta");
    CHECK(std::string(tokens[2]) == "gamma");
}

TEST_CASE("Tokenizer handles degenerate input", "[Util][Tokenizer]")
{
    SECTION("empty string yields no tokens")
    {
        Tokenizer tokens("", ' ');
        CHECK(tokens.size() == 0);
    }

    SECTION("string without separator yields a single token")
    {
        Tokenizer tokens("alpha", ' ');
        REQUIRE(tokens.size() == 1);
        CHECK(std::string(tokens[0]) == "alpha");
    }

    SECTION("empty tokens are kept by default")
    {
        Tokenizer tokens("1,,2", ',');
        REQUIRE(tokens.size() == 3);
        CHECK(std::string(tokens[1]).empty());
    }

    SECTION("empty tokens can be dropped")
    {
        Tokenizer tokens("1,,2", ',', 0, false);
        REQUIRE(tokens.size() == 2);
        CHECK(std::string(tokens[0]) == "1");
        CHECK(std::string(tokens[1]) == "2");
    }

    SECTION("a trailing separator does not produce a token")
    {
        Tokenizer tokens("1,2,", ',');
        CHECK(tokens.size() == 2);
    }
}

TEST_CASE("Tokenizer is iterable", "[Util][Tokenizer]")
{
    Tokenizer tokens("1 2 3", ' ');
    std::string joined;
    for (Tokenizer::const_iterator itr = tokens.begin(); itr != tokens.end(); ++itr)
        joined += *itr;

    CHECK(joined == "123");
}

TEST_CASE("stripLineInvisibleChars collapses invisible characters", "[Util]")
{
    SECTION("runs of invisible characters become a single space")
    {
        std::string str = "alpha \t\n beta";
        stripLineInvisibleChars(str);
        CHECK(str == "alpha beta");
    }

    SECTION("leading invisible characters are collapsed too")
    {
        std::string str = "  alpha";
        stripLineInvisibleChars(str);
        CHECK(str == " alpha");
    }

    SECTION("strings containing an interface link are cleared")
    {
        std::string str = "|TInterface\\Icons\\Icon:1|t";
        stripLineInvisibleChars(str);
        CHECK(str.empty());
    }

    SECTION("clean strings are left untouched")
    {
        std::string str = "alpha beta";
        stripLineInvisibleChars(str);
        CHECK(str == "alpha beta");
    }
}

TEST_CASE("secsToTimeString formats seconds", "[Util]")
{
    CHECK(secsToTimeString(0) == "0 Second(s).");
    CHECK(secsToTimeString(0, true) == "0s");
    CHECK(secsToTimeString(3661) == "1 Hour(s) 1 Minute(s) 1 Second(s).");
    CHECK(secsToTimeString(3661, true) == "1h1m1s");
    CHECK(secsToTimeString(DAY + HOUR, true) == "1d1h");
    CHECK(secsToTimeString(90, true) == "1m30s");
}

TEST_CASE("secsToTimeString can print hours only", "[Util]")
{
    CHECK(secsToTimeString(DAY + HOUR + 61, true, true) == "1d1h");
    // hours are always printed in hoursOnly mode, even when zero
    CHECK(secsToTimeString(61, true, true) == "0h");
}

TEST_CASE("TimeStringToSecs parses time strings", "[Util]")
{
    CHECK(TimeStringToSecs("1d") == DAY);
    CHECK(TimeStringToSecs("2h30m") == 2 * HOUR + 30 * MINUTE);
    CHECK(TimeStringToSecs("1d1h1m1s") == DAY + HOUR + MINUTE + 1);
    CHECK(TimeStringToSecs("") == 0);
    // digits without a unit are ignored
    CHECK(TimeStringToSecs("10") == 0);
    // an unknown unit aborts parsing
    CHECK(TimeStringToSecs("1h5x") == 0);
}

TEST_CASE("MoneyStringToMoney converts money strings to copper", "[Util]")
{
    CHECK(MoneyStringToMoney("10g") == 100000);
    CHECK(MoneyStringToMoney("10s") == 1000);
    CHECK(MoneyStringToMoney("10c") == 10);
    CHECK(MoneyStringToMoney("1g 2s 3c") == 10203);
}

TEST_CASE("MoneyStringToMoney rejects malformed money strings", "[Util]")
{
    CHECK(MoneyStringToMoney("") == 0);
    CHECK(MoneyStringToMoney("100") == 0);
    // a single token must not mix units
    CHECK(MoneyStringToMoney("10g5s") == 0);
}

TEST_CASE("TimeToTimestampStr formats a timestamp", "[Util]")
{
    time_t const time = 1234567890;
    std::string const timestamp = TimeToTimestampStr(time);

    // format is YYYY-MM-DD_HH-MM-SS, the actual values depend on the local timezone
    REQUIRE(timestamp.size() == 19);
    CHECK(timestamp[4] == '-');
    CHECK(timestamp[7] == '-');
    CHECK(timestamp[10] == '_');
    CHECK(timestamp[13] == '-');
    CHECK(timestamp[16] == '-');

    tm date;
    localtime_r(&time, &date);
    CHECK(timestamp.substr(0, 4) == std::to_string(date.tm_year + 1900));
}

TEST_CASE("IsIPAddress validates ip addresses", "[Util]")
{
    CHECK(IsIPAddress("127.0.0.1"));
    CHECK(IsIPAddress("192.168.0.42"));
    CHECK_FALSE(IsIPAddress(nullptr));
    CHECK_FALSE(IsIPAddress(""));
    CHECK_FALSE(IsIPAddress("not an address"));
}

TEST_CASE("ByteArrayToHexStr converts bytes to a hex string", "[Util]")
{
    uint8 const bytes[] = { 0x00, 0x0F, 0xDE, 0xAD };

    CHECK(ByteArrayToHexStr(bytes, 4) == "000FDEAD");
    CHECK(ByteArrayToHexStr(bytes, 4, true) == "ADDE0F00");
    CHECK(ByteArrayToHexStr(bytes, 0).empty());
}

TEST_CASE("HexStrToByteArray converts a hex string to bytes", "[Util]")
{
    SECTION("in order")
    {
        uint8 bytes[2] = { };
        HexStrToByteArray("DEAD", bytes);
        CHECK(bytes[0] == 0xDE);
        CHECK(bytes[1] == 0xAD);
    }

    SECTION("reversed")
    {
        uint8 bytes[2] = { };
        HexStrToByteArray("DEAD", bytes, true);
        CHECK(bytes[0] == 0xAD);
        CHECK(bytes[1] == 0xDE);
    }

    SECTION("strings with an odd length are ignored")
    {
        uint8 bytes[2] = { 0x11, 0x22 };
        HexStrToByteArray("DEA", bytes);
        CHECK(bytes[0] == 0x11);
        CHECK(bytes[1] == 0x22);
    }
}

TEST_CASE("ByteArrayToHexStr and HexStrToByteArray round trip", "[Util]")
{
    uint8 const input[] = { 0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF };
    uint8 output[8] = { };

    HexStrToByteArray(ByteArrayToHexStr(input, 8), output);
    CHECK(std::equal(input, input + 8, output));
}

TEST_CASE("StringToBool recognizes truthy strings", "[Util]")
{
    CHECK(StringToBool("1"));
    CHECK(StringToBool("true"));
    CHECK(StringToBool("TRUE"));
    CHECK(StringToBool("Yes"));

    CHECK_FALSE(StringToBool(""));
    CHECK_FALSE(StringToBool("0"));
    CHECK_FALSE(StringToBool("false"));
    CHECK_FALSE(StringToBool("anything else"));
}

TEST_CASE("Percentage helpers", "[Util]")
{
    SECTION("CalculatePct returns the percentage of a value")
    {
        CHECK(CalculatePct(200, 50) == 100);
        CHECK(CalculatePct(200, 0) == 0);
        CHECK(CalculatePct(200, -50) == -100);
    }

    SECTION("AddPct adds the percentage to the value in place")
    {
        int32 base = 200;
        CHECK(AddPct(base, 10) == 220);
        CHECK(base == 220);
    }

    SECTION("ApplyPct replaces the value with its percentage")
    {
        int32 base = 200;
        CHECK(ApplyPct(base, 10) == 20);
        CHECK(base == 20);
    }

    SECTION("ApplyPercentModFloatVar applies and removes a modifier")
    {
        float value = 100.0f;
        ApplyPercentModFloatVar(value, 50.0f, true);
        CHECK(value == Approx(150.0f));
        ApplyPercentModFloatVar(value, 50.0f, false);
        CHECK(value == Approx(100.0f));
    }

    SECTION("ApplyPercentModFloatVar never zeroes the value")
    {
        float value = 100.0f;
        ApplyPercentModFloatVar(value, -100.0f, true);
        CHECK(value > 0.0f);
    }
}

TEST_CASE("RoundToInterval clamps a value", "[Util]")
{
    int32 value = 15;
    CHECK(RoundToInterval(value, 0, 10) == 10);
    CHECK(value == 10);

    value = -5;
    CHECK(RoundToInterval(value, 0, 10) == 0);

    value = 5;
    CHECK(RoundToInterval(value, 0, 10) == 5);
}

TEST_CASE("Character classification helpers", "[Util]")
{
    CHECK(isBasicLatinCharacter(L'a'));
    CHECK(isBasicLatinCharacter(L'Z'));
    CHECK_FALSE(isBasicLatinCharacter(L'0'));
    CHECK_FALSE(isBasicLatinCharacter(wchar_t(0x0410)));

    CHECK(isExtendedLatinCharacter(wchar_t(0x00C0)));
    CHECK(isExtendedLatinCharacter(L'a'));
    CHECK_FALSE(isExtendedLatinCharacter(wchar_t(0x0410)));

    CHECK(isCyrillicCharacter(wchar_t(0x0410)));
    CHECK_FALSE(isCyrillicCharacter(L'a'));

    CHECK(isEastAsianCharacter(wchar_t(0x4E00)));
    CHECK_FALSE(isEastAsianCharacter(L'a'));

    CHECK(isNumeric(L'5'));
    CHECK(isNumeric('5'));
    CHECK(isNumeric("12345"));
    CHECK_FALSE(isNumeric("123a"));
    CHECK(isNumericOrSpace(L' '));
    CHECK_FALSE(isNumericOrSpace(L'a'));
}

TEST_CASE("String classification helpers", "[Util]")
{
    CHECK(isBasicLatinString(L"abc", false));
    CHECK_FALSE(isBasicLatinString(L"abc 1", false));
    CHECK(isBasicLatinString(L"abc 1", true));

    CHECK(isExtendedLatinString(std::wstring(1, wchar_t(0x00C0)), false));
    CHECK(isCyrillicString(std::wstring(1, wchar_t(0x0410)), false));
    CHECK(isEastAsianString(std::wstring(1, wchar_t(0x4E00)), false));
}

TEST_CASE("Wide character case conversion", "[Util]")
{
    CHECK(wcharToUpper(L'a') == L'A');
    CHECK(wcharToUpper(wchar_t(0x0430)) == wchar_t(0x0410));    // cyrillic a
    CHECK(wcharToUpper(L'1') == L'1');

    CHECK(wcharToLower(L'A') == L'a');
    CHECK(wcharToLower(wchar_t(0x0410)) == wchar_t(0x0430));

    // only basic latin characters are converted
    CHECK(wcharToUpperOnlyLatin(L'a') == L'A');
    CHECK(wcharToUpperOnlyLatin(wchar_t(0x0430)) == wchar_t(0x0430));

    std::wstring str = L"aBcD";
    wstrToUpper(str);
    CHECK(str == L"ABCD");
    wstrToLower(str);
    CHECK(str == L"abcd");
}

TEST_CASE("Utf8 conversion round trips", "[Util][Utf8]")
{
    std::string const utf8str = "\xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82";    // russian "Привет"

    std::wstring wstr;
    REQUIRE(Utf8toWStr(utf8str, wstr));
    CHECK(wstr.size() == 6);

    std::string converted;
    REQUIRE(WStrToUtf8(wstr, converted));
    CHECK(converted == utf8str);
}

TEST_CASE("Utf8toWStr writes into a fixed size buffer", "[Util][Utf8]")
{
    SECTION("buffer large enough")
    {
        wchar_t buffer[16];
        size_t size = 16;
        REQUIRE(Utf8toWStr("abc", buffer, size));
        CHECK(size == 3);
        CHECK(std::wstring(buffer) == L"abc");
    }

    SECTION("buffer too small")
    {
        wchar_t buffer[2];
        size_t size = 1;
        CHECK_FALSE(Utf8toWStr("abc", buffer, size));
        CHECK(size == 0);
        CHECK(buffer[0] == L'\0');
    }
}

TEST_CASE("utf8length counts codepoints", "[Util][Utf8]")
{
    std::string utf8str = "\xD0\x9F\xD1\x80\xD0\xB8";    // 3 cyrillic characters, 6 bytes
    CHECK(utf8str.size() == 6);
    CHECK(utf8length(utf8str) == 3);

    std::string empty;
    CHECK(utf8length(empty) == 0);
}

TEST_CASE("utf8length clears invalid strings", "[Util][Utf8]")
{
    std::string invalid = "\xFF\xFE";
    CHECK(utf8length(invalid) == 0);
    CHECK(invalid.empty());
}

TEST_CASE("utf8truncate cuts to the given amount of codepoints", "[Util][Utf8]")
{
    SECTION("multibyte string")
    {
        std::string utf8str = "\xD0\x9F\xD1\x80\xD0\xB8";    // 3 cyrillic characters
        utf8truncate(utf8str, 2);
        CHECK(utf8length(utf8str) == 2);
        CHECK(utf8str == "\xD0\x9F\xD1\x80");
    }

    SECTION("strings shorter than the limit are untouched")
    {
        std::string utf8str = "abc";
        utf8truncate(utf8str, 5);
        CHECK(utf8str == "abc");
    }

    SECTION("invalid strings are cleared")
    {
        std::string invalid = "abc\xFF\xFE";
        utf8truncate(invalid, 2);
        CHECK(invalid.empty());
    }
}

TEST_CASE("Utf8ToUpperOnlyLatin uppercases latin characters only", "[Util][Utf8]")
{
    std::string str = "abc";
    REQUIRE(Utf8ToUpperOnlyLatin(str));
    CHECK(str == "ABC");

    std::string cyrillic = "\xD0\xBF\xD1\x80";    // lowercase cyrillic
    REQUIRE(Utf8ToUpperOnlyLatin(cyrillic));
    CHECK(cyrillic == "\xD0\xBF\xD1\x80");
}

TEST_CASE("Utf8FitTo searches case insensitively", "[Util][Utf8]")
{
    CHECK(Utf8FitTo("Hello World", L"world"));
    CHECK(Utf8FitTo("Hello World", L"hello"));
    CHECK_FALSE(Utf8FitTo("Hello World", L"missing"));
}

TEST_CASE("utf8ToConsole and consoleToUtf8 round trip", "[Util][Utf8]")
{
    std::string console;
    REQUIRE(utf8ToConsole("abc", console));

    std::string utf8str;
    REQUIRE(consoleToUtf8(console, utf8str));
    CHECK(utf8str == "abc");
}

TEST_CASE("GetMainPartOfName strips declension endings", "[Util]")
{
    // cyrillic "Иванова" in genitive case (declension 1) loses its last character
    std::wstring const name = L"\x0418\x0432\x0430\x043D\x043E\x0432\x0430";
    CHECK(GetMainPartOfName(name, 1) == L"\x0418\x0432\x0430\x043D\x043E\x0432");

    // non cyrillic names are returned unchanged
    CHECK(GetMainPartOfName(L"Arthas", 1) == L"Arthas");

    // declensions above 5 are not supported
    CHECK(GetMainPartOfName(name, 6) == name);
}

TEST_CASE("flag128 stores four parts", "[Util][flag128]")
{
    flag128 flag(1, 2, 3, 4);

    CHECK(flag[0] == 1);
    CHECK(flag[3] == 4);
    CHECK(flag.IsEqual(1, 2, 3, 4));
    CHECK_FALSE(flag.IsEqual(1, 2, 3, 5));

    flag.Set(5, 6, 7, 8);
    CHECK(flag.IsEqual(5, 6, 7, 8));
}

TEST_CASE("flag128 supports bitwise operations", "[Util][flag128]")
{
    flag128 const left(0x1, 0x1, 0x1, 0x1);
    flag128 const right(0x3, 0x0, 0x0, 0x0);

    CHECK(flag128(left & right).IsEqual(0x1, 0, 0, 0));
    CHECK(flag128(left | right).IsEqual(0x3, 0x1, 0x1, 0x1));
    CHECK(flag128(left ^ right).IsEqual(0x2, 0x1, 0x1, 0x1));
    CHECK((~flag128(0, 0, 0, 0)).IsEqual(0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF));

    CHECK(left.HasFlag(0x1));
    CHECK_FALSE(left.HasFlag(0x2, 0x2, 0x2, 0x2));

    flag128 assigned;
    CHECK_FALSE(bool(assigned));
    CHECK(!assigned);
    assigned = left;
    CHECK(bool(assigned));
    CHECK(assigned == left);
    CHECK(assigned != right);

    assigned &= right;
    CHECK(assigned.IsEqual(0x1, 0, 0, 0));
    assigned |= right;
    CHECK(assigned.IsEqual(0x3, 0, 0, 0));
    assigned ^= right;
    CHECK(assigned.IsEqual(0, 0, 0, 0));
}

TEST_CASE("flag128 orders by the most significant part first", "[Util][flag128]")
{
    CHECK(flag128(1, 1, 1, 0) < flag128(0, 0, 0, 1));
    CHECK(flag128(1, 0, 0, 0) < flag128(2, 0, 0, 0));
    CHECK_FALSE(flag128(1, 1, 1, 1) < flag128(1, 1, 1, 1));
}

TEST_CASE("CompareValues compares by comparison type", "[Util]")
{
    CHECK(CompareValues(COMP_TYPE_EQ, 5, 5));
    CHECK_FALSE(CompareValues(COMP_TYPE_EQ, 5, 6));
    CHECK(CompareValues(COMP_TYPE_HIGH, 6, 5));
    CHECK(CompareValues(COMP_TYPE_LOW, 5, 6));
    CHECK(CompareValues(COMP_TYPE_HIGH_EQ, 5, 5));
    CHECK(CompareValues(COMP_TYPE_LOW_EQ, 5, 5));
}

TEST_CASE("HookList stores callbacks", "[Util][HookList]")
{
    HookList<int> list;
    list += 1;
    list += 2;
    REQUIRE(list.size() == 2);
    CHECK(*list.begin() == 1);

    list -= 1;
    REQUIRE(list.size() == 1);
    CHECK(*list.begin() == 2);
}

TEST_CASE("Finder matches struct members in a map", "[Util][Finder]")
{
    struct Entry
    {
        int Id;
    };

    std::map<int, Entry> entries;
    entries[1] = Entry{ 10 };
    entries[2] = Entry{ 20 };

    auto itr = std::find_if(entries.begin(), entries.end(), Finder<int, Entry>(20, &Entry::Id));
    REQUIRE(itr != entries.end());
    CHECK(itr->first == 2);

    CHECK(std::find_if(entries.begin(), entries.end(), Finder<int, Entry>(30, &Entry::Id)) == entries.end());
}
