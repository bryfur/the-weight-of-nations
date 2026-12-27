#pragma once
namespace {
std::string flagName(std::string flag) {
    static const std::array<std::pair<const char*, const char*>, 16> peoples = {{{"United Kingdom", "British"}, {"Germany", "German"}, {"Norway", "Norwegian"}, {"Sweden", "Swedish"}, {"Denmark", "Danish"}, {"Netherlands", "Dutch"}, {"France", "French"}, {"Finland", "Finnish"}, {"Poland", "Polish"}, {"Greece", "Greek"}, {"Belgium", "Belgian"}, {"Italy", "Italian"}, {"Soviet Union", "Soviet"}, {"Estonia", "Estonian"}, {"Latvia", "Latvian"}, {"Spain", "Spanish"}}};
    for (auto& [a, b] : peoples) if (flag == a) flag = b;
    return flag;
}
bool sheltered(const std::string& id) { return id == "ore_narvik" || id == "ger_norway"; }
bool exemptBasin(const std::string& name) { return name == "Skagerrak"; }
int convoyCapacity(bool ocean, int elapsed) {
    // At first ships wait for orders and for convoys: "merchant shipping traffic is at a low level", B.d.U. early in September 1939, "it will rise again about the
    // beginning of October". Britain's imports were 2.8 million tons in September 1939, 3.1, 3.5, 3.7 and 3.8 in January, of some 4.6 in peace (Hancock and Gowing, British War
    // Economy, chapter 4): so 600 of 1000 at first and two more each day, to 900, on the ocean; along the coast four weeks of it. Fitted to those five months.
    return ocean ? std::min(900, 600 + elapsed / 12) : elapsed < 28 * 24 ? 600 : 1000;
}
}
