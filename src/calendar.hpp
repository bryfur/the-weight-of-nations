// The one calendar of this program. Day 0 is 1 January 1936, for every start and every library; hour 0 is its midnight, month 0 its January. So no
// day that matters is negative, and -1 can go on meaning "never". Nothing but whole numbers: the same on every machine.
//
// When a war begins is not written here: it belongs to that war (campaign::Campaign::start, from data/starts.tsv), so that a copied war and a
// test with two starts can live side by side. Chance, and every rhythm that is not of the day itself, count from there.
#pragma once
#include <strategikon/time.hpp>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace calendar {

// When something was built: "1936-1938", "1938-05", "1937-08 1939-06", from the first day of it to the last; a single month or year is both. False, and
// nothing changed, if there is no date in it.
inline bool span(const std::string& s, int& from, int& to) {
    auto digit = [&](size_t i) { return i < s.size() && s[i] >= '0' && s[i] <= '9'; };
    int first = 0, firstMonth = 0, last = 0, lastMonth = 0;
    for (size_t i = 0; i < s.size();) {
        if (!digit(i)) { ++i; continue; }
        const int y = std::atoi(s.c_str() + i);
        i += 4;
        int m = 0;
        if (i < s.size() && s[i] == '-' && digit(i + 1) && digit(i + 2) && !digit(i + 3)) m = std::atoi(s.c_str() + i + 1), i += 3;
        if (y <= 1800 || y >= 2000) continue;
        if (m > 12) return false;
        if (!first) first = y, firstMonth = m;
        last = y, lastMonth = m;
    }
    if (!first) return false;
    if (!lastMonth) lastMonth = 12;
    from = dayOf(first, firstMonth ? firstMonth : 1, 1);
    to = dayOf(last, lastMonth, daysIn(last, lastMonth));
    return true;
}
// How much of it stands on a day, 0 to 1. What the tables call its strength is that of 1 September 1939, though building may have gone on.
inline float share(int day, int from, int to) {
    constexpr int reference = dayOf(1939, 9, 1);
    if (from <= reference && to > reference) to = reference;
    return day >= to ? 1.0f : day < from ? 0.0f : float(day - from + 1) / float(to - from + 1);
}

static_assert(dayOf(1939, 9, 1) == 1339 && dateOf(1339).year == 1939 && dateOf(1339).month == 9 && dateOf(1339).day == 1 && monthOf(1339) == 44 && dateOfMonth(44).month == 9);
static_assert(dayOf(1936, 1, 1) == 0 && dateOf(-1).year == 1935 && dateOf(-1).month == 12 && monthOf(-1) == -1 && dateOfMonth(-1).month == 12 && dateOf(dayOf(1940, 2, 29)).day == 29);

}  // namespace calendar
