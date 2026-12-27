#include "states/states.hpp"
#include "states/phrase.hpp"
namespace states {
// "the Soviet Union" in a sentence, "The Soviet Union" where it begins.
std::string States::the(int p) const {
    const std::string& n = data->powers[size_t(p)].name;
    return n == "Soviet Union" || n == "United Kingdom" || n == "Netherlands" || n == "United States" || n == "Philippines" || n == "Dominican Republic" ? "the " + n : n;
}
std::string States::The(int p) const { std::string t = the(p); t[0] = char(std::toupper(static_cast<unsigned char>(t[0]))); return t; }
std::string States::does(int p, const std::string& rest) const { return p == player ? "We" + phrase::ours(rest) : The(p) + rest; }

bool States::receivesBriefs() const { return data->powers[size_t(player)].id != "DE"; }
std::string States::told(const std::string& text) const {
    if (player < 0) return text;
    std::string t = phrase::toUs(text, the(player));
    return data->powers[size_t(player)].id != "GB" ? t : phrase::toUs(t, "Britain");
}
// Where each of the rows of a saved war stands today, -1: it is gone. A war of before that day had these rows and no others, in today's order.
std::vector<int> States::rowsOf(const std::vector<uint32_t>& saved, int which, bool names) const {
    std::vector<int> at;
    if (names) {
        std::map<uint32_t, int> now;
        const auto l = rowsNamed(which);
        for (size_t i = 0; i < l.size(); ++i) now[l[i]] = int(i);
        for (uint32_t n : saved) { const auto k = now.find(n); at.push_back(k == now.end() ? -1 : k->second); }
        return at;
    }
    const int de = data->power("DE"), fr = data->power("FR");
    auto old = [&](const Row& a) { return a.step < 0 && !(a.army && data->start >= "1939") && (a.army || a.dice < 1000 || a.power == de || a.power == fr); };          // 1000 and more: out of a folder of data/countries
    if (which == 0) for (size_t i = 0; i < data->acts.size(); ++i) if (old(data->acts[i])) at.push_back(int(i));
    if (which == 1) for (size_t i = 0; i < data->offers.size(); ++i) if (old(data->acts[size_t(data->offers[i].row)])) at.push_back(int(i));
    if (which == 2) for (size_t i = 0; i < data->matters.size(); ++i) if (const auto& m = data->matters[i]; m.power == fr && m.topic != "What the manoeuvres showed" && m.topic != "Young lieutenants" && m.topic != "Motorcycles or pigeons") at.push_back(int(i));
    return at;
}
}
