#pragma once
#include <string>
namespace nation {
inline constexpr int firstYear = 1900;
inline constexpr char programmeCause[] = "augustprogramme", mobilisationCause[] = "level:DE-3";
inline constexpr int baseYear = 1939, baseMonth = 9;
inline constexpr int earliestCohort = 1880, latestCohort = 1930;
inline constexpr int oldestDraft = 1900, youngestDraft = 1920;
inline constexpr char civilGoods[] = "civil_goods_1939";
// How a country's books are written: names.tsv of its folder. Without one they are Germany's.
struct Names {
    std::string land = "Germany", people = "Germans", books = "the Reich", money = "Reichsmark", bank = "The Reichsbank", boats = "U-boats", builders = "German builders";
    // Who puts the questions of the quiet months (winter.cpp): rows office.* of names.tsv.
    std::string army = "War Office", arms = "Ministry of Supply", air = "Air Ministry", hands = "Ministry of Labour", fuel = "Petroleum Department", rail = "The railways";
    std::string forced, holder, labour;         // who is made to work by force in these books, by whom, and at what: the row `foreign` of curves.tsv, for the report. Empty: nobody
    std::string weak;                           // what the reader of the report has to know about its figures, as long as it is so
    double rate = 1;                            // of its money for a Reichsmark, in which the engine reckons
    bool capitalized() const { return german; }
    bool german = true;                         // what only Germany's report has to say
};
}
