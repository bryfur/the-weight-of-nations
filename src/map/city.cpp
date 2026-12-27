// The inside of cities, as they were built about 1939 (data/map/cores.tsv): closed blocks of tenements along the streets, corner houses at the
// crossings, rows, villas and works; what lay between is paved, not grass.
//
// Real: the streets, and roughly where which kind of quarter was. Invented: every house. The blocks are found from the streets: every bend and crossing
// is a node, and a house front runs along the left side of a street from one corner to the next, cut into as many houses as fit without a gap.
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>
#include <unordered_map>

namespace map {
namespace {
constexpr float kPi = 3.14159265f;
}

void World::readCores(const std::string& all, std::vector<Core>& to) {
    std::istringstream in(all);
    static constexpr const char* names[] = {"old", "inner", "rows", "works", "villas", "square"};
    for (std::string l; std::getline(in, l);) {
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (l.empty() || l[0] == '#' || c.size() < 8) continue;
        const auto kind = std::find(std::begin(names), std::end(names), c[0]);
        if (kind == std::end(names)) continue;
        Core o;
        o.kind = Core::Kind(kind - names);
        project(chart, std::atof(c[2].c_str()), std::atof(c[3].c_str()), o.x, o.y);
        o.length = std::strtof(c[4].c_str(), nullptr), o.width = std::strtof(c[5].c_str(), nullptr), o.turn = std::strtof(c[6].c_str(), nullptr) * kPi / 180;
        if (!c[7].empty()) o.grid = std::strtof(c[7].c_str(), nullptr) * kPi / 180;
        // Whose houses, if not those of the region around: a region of its own that lies nowhere.
        if (const std::string stem = c.size() > 10 ? c[10] : ""; !stem.empty()) {
            auto r = std::find_if(regions.begin(), regions.end(), [&](auto& a) { return !a.stems.empty() && a.stems[0] == stem; });
            if (r == regions.end() && regions.size() < kMostRegions) {
                Region a;
                a.name = stem + " cities", a.stems = {stem}, a.west = 1, a.east = -1;
                r = regions.insert(regions.end(), std::move(a));
            }
            if (r != regions.end()) o.region = int(r - regions.begin());
        }
        if (o.length > 0 && o.width > 0) to.push_back(o);
    }
}
void World::openCores(const std::string& path) {
    std::string all;
    for (const std::string& p : {path, std::string("data/map/cores_docks.tsv")}) {       // the second by tools/map/harbours_west.py
        std::ifstream f(p, std::ios::binary);
        all.append(std::istreambuf_iterator<char>(f), {});
    }
    if (all.empty()) return;
    add(all.data(), all.size());
    readCores(all, cores_);
    std::ifstream f("data/map/cores_seen.tsv", std::ios::binary);       // for the picture alone, so it is not added
    readCores({std::istreambuf_iterator<char>(f), {}}, seenCores_);
    // Great towns without a row: a round heart, by the people who lived there. The size is a rule of ours, set by Warsaw.
    const size_t listed = cores_.size();
    std::vector<Core> more;
    for (auto& p : places) {
        if (p.people < 60000) continue;
        const float r = 2600 * std::sqrt(float(p.people) / 1.3e6f);
        bool near = false;
        for (size_t i = 0; i < listed && !near; ++i) near = std::hypot(cores_[i].x - p.x, cores_[i].y - p.y) < 6000 + cores_[i].length;
        for (auto& o : more) near |= std::hypot(o.x - p.x, o.y - p.y) < o.length + r;
        if (!near) more.push_back({Core::Inner, p.x, p.y, r, r * 0.8f, 0.4f * float(p.row % 8), NAN, -1});
    }
    cores_.insert(cores_.begin(), more.begin(), more.end()), ruled_ = more.size();
}

void World::openCityHouses(const std::string& path) {
    for (int k : {0, 1}) if (fixtureModels.size() < 255) wall_[k] = int(fixtureModels.size()), fixtureModels.push_back(k ? "Embankment_2" : "Embankment_1");
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (l.empty() || l[0] == '#' || c.size() < 5 || c[0] == "city") continue;
        CityLook o{0, 0, std::strtof(c[3].c_str(), nullptr), 0};
        project(chart, std::atof(c[1].c_str()), std::atof(c[2].c_str()), o.x, o.y);
        auto colour = [&](size_t i) { const auto v = i < c.size() ? uint32_t(std::strtoul(c[i].c_str(), nullptr, 16)) : 0u; return v >> 16 | (v & 0xff00) | (v & 0xff) << 16; };
        if (c.size() > 7 && !c[7].empty()) o.share = uint32_t(std::clamp(std::atoi(c[5].c_str()) * 255 / 100, 0, 255)), o.tile = colour(6), o.slate = colour(7), o.wall = colour(8);
        Region a;
        a.name = c[0], a.west = 1, a.east = -1;                 // it lies nowhere: only whoever asks for the city finds it
        std::istringstream list(c[4]);
        for (std::string s; std::getline(list, s, ',');) a.stems.push_back(s);
        const auto same = std::find_if(regions.begin(), regions.end(), [&](auto& r) { return r.west > r.east && r.stems == a.stems; });      // two towns with the same houses are one region
        o.region = int(same - regions.begin());
        if (same == regions.end()) { if (regions.size() >= kMostRegions) continue; regions.push_back(std::move(a)); }
        cityLooks.push_back(o);
    }
}
}
