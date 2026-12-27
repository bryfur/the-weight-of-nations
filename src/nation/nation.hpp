#pragma once
#include "nation/industry.hpp"
namespace nation {
// start: the day it begins. What is different then is in a folder of that name, "1936-01-01"; all else is the same for every start. The files
// in the folder itself describe 1 September 1939.
using Shelf = std::map<std::string, std::string>;               // tables that lie in no folder: name and text, made by the rule in lands.hpp
bool load(const std::string& folder, Files& f, std::string& error, const std::string& start = "1939-09-01", const Shelf* shelf = nullptr);
std::string findData(const std::string& program);               // data/nation beside the program or above the current folder

// The hours of the week and the worth of the money are the government's and stand on no page of the plan: they follow history even where all else does not.
bool governs(std::string_view key);
// History's decisions of today, and one event. The campaign uses these; what the fronts do and which regions are held it knows itself.
void decide(const Files& f, Economy& e);
Policy asHistory(const Files& f, const Economy& e);              // all that history had decided by today, without his answers
void lapse(const Files& f, Economy& e);         // the same for one who follows his own plan: what he settled for a time only goes back to what it was
// An answer from the desk: a dial by the name set() knows, on any day, until that day; then decide() or lapse() takes it back.
void decree(Economy& e, const std::string& key, int64_t value, int until);
// The same by so many per cent of what would hold on each of those days without it: history's value of that day, or his own plan's.
void tilt(Economy& e, const std::string& key, int percent, int until);
inline std::pair<int64_t, int64_t> dial(const Economy& e, const std::string& key) { return e.dial(key); }
bool happen(const Change& c, Economy& e);
// A war beyond the map, or one of others that eats this country's stores: rows away.FRONT.WHAT of events_history.tsv, what they ask for a day on top of the fronts, by the calendar.
void beyond(const Files& f, const Economy& e, Demand& d);
// How many of the reserve a small war or a crisis has under arms today beside the classes: rows recall of events_history.tsv, the last whose war is fought (or that names none). fought: is it at war with that country?
int64_t recalls(const Files& f, int day, const std::function<bool(const std::string&)>& fought);
std::vector<const Fact*> record(const Data& d, int month);      // what was done in a month
// The closing reckoning, for the end of the war: what was done in all, as history has it, and what this economy took. Lines that begin
// with '#' are headings. others: what was done by others than Germany.
// Before the war it is the record of these years, to the day on which history's war began.
// "HERBERT p. 194; YAHAD" with the titles in the places of the keys, out of the sources.tsv of a country's folder and of data/nation.
std::string titles(const std::string& keys, const std::string& country, const std::string& common);
std::string told(const Data& d, const Fact& f);                 // the entry as a page has it: who, where that has to be said; what; and its source
std::string cited(const Data& d, const Fact& f);                // " [its source]", as the reader of a page gets it
std::vector<std::string> reckoning(const Economy& e, bool others);
std::vector<const Fact*> recordOf(const Data& d, int year);     // what was done in a year, by whomever
// A year of the economy in figures, beside the year before and the same one as history had it. -1: not known.
struct Figure { std::string name, unit; double now = -1, before = -1, history = -1; int digits = 0; bool cost = false; };
std::vector<Figure> yearly(const Economy& e, const Files& f, int year);
// The army asks for the weapons it is short of: a fifteenth a day, each front by its weight.
void ask(const Economy& e, Demand& d, const int64_t (&weight)[kFronts]);

// The war as it went, for running the economy alone: applies the decisions and events of a day and makes up the demand.
struct Replay {
    const Files& files;
    size_t choice = 0, event = 0;
    int64_t rate[kFronts][64] = {};             // daily needs in force
    bool choices = true;                        // false: leave the policy alone
    explicit Replay(const Files& f) : files(f) {}
    Demand day(Economy& e);                     // call before Economy::day
};

}  // namespace nation
