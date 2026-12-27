// Harbours: quays, moles, cranes and sheds along the water (data/map/harbours.tsv), berths, and how deep the water is.
//
// The table draws lines; here they are cut into pieces a model long, the ground is brought up to the paving behind a quay, and the water is made
// water right up to its wall. Depths: GEBCO (tools/map/depth.py), at least what a harbour's berths need, and for rivers a rule of ours.
#include "map/source.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <unordered_map>
#include <zstd.h>

namespace map {
namespace {
constexpr float kPi = 3.14159265f;
// Length along x, depth across, and what the piece stands on. Sizes as in tools/assets/build/harbour.py.
enum Stands : uint8_t { Paving, Ground, Afloat };       // 2.2 m over the water; on the land as it is; on the water
struct Size { const char* stem; float x, y; Stands on; };
constexpr Size kSizes[] = {{"QuayTimber", 24, 8, Paving}, {"QuayEnd", 10, 10, Paving}, {"Quay", 24, 10, Paving}, {"Jetty", 24, 8, Paving}, {"MoleHead", 16, 16, Paving}, {"MoleLight", 3, 3, Paving}, {"Mole", 24, 12, Paving}, {"Breakwater", 24, 18, Paving},
                           {"CraneQuay", 10, 11, Paving}, {"CraneCoal", 14, 70, Paving}, {"CraneHammer", 14, 14, Paving}, {"CraneFloat", 30, 18, Afloat}, {"HarbourShed", 60, 26, Ground}, {"Warehouse", 28, 22, Ground}, {"Wharf", 22, 18, Ground}, {"GrainSilo", 66, 21, Ground}, {"Heap", 40, 40, Ground},
                           {"FloatingDock", 150, 34, Afloat}, {"Slip", 150, 26, Paving}, {"DryDock", 180, 34, Paving}, {"Lock", 110, 24, Paving}, {"LandingStage", 30, 8, Afloat}, {"FerryRamp", 14, 8, Paving}, {"Buoy", 2, 2, Afloat}, {"Lighthouse", 9, 9, Ground}, {"Boathouse", 8, 5, Ground},
                           {"MaginotTurretGun", 16, 16, Ground}, {"MaginotTurretMg", 12, 12, Ground}, {"MaginotCasemateGun", 30, 18, Ground}, {"MaginotCasemate", 24, 14, Ground}, {"MaginotCupola", 4, 4, Ground},      // data/map/ouvrages.tsv
                           {"MaginotEntranceMen", 18, 14, Ground}, {"MaginotEntranceStores", 24, 30, Ground}, {"MaginotRails", 24, 12, Ground}, {"MaginotWire", 24, 14, Ground}};
const Size& sizeOf(const std::string& model) {
    for (auto& s : kSizes) if (model.starts_with(s.stem)) return s;
    static constexpr Size other{"", 10, 10, Ground};
    return other;
}
}  // namespace

void World::openHarbours(const std::string& path) {
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (l.empty() || l[0] == '#' || c.size() < 9 || c[0] == "kind") continue;
        if (std::atoi(c[7].c_str()) > 1939) continue;           // built during the war
        std::vector<double> xy;
        for (const char* p = c[3].c_str(); *p;) {
            char* e;
            const double lon = std::strtod(p, &e), lat = std::strtod(e, &e);
            if (e == p) break;
            double x, y;
            project(chart, lon, lat, x, y), xy.push_back(x), xy.push_back(y);
            p = *e == ';' ? e + 1 : e;
        }
        if (xy.size() < 2) continue;
        const float turn = std::strtof(c[4].c_str(), nullptr) * kPi / 180;
        if (c[0] == "berth") {
            Berth b;
            b.harbour = c[1], b.x = xy[0], b.y = xy[1], b.heading = turn, b.length = std::strtof(c[5].c_str(), nullptr), b.depth = std::strtof(c[6].c_str(), nullptr);
            b.side = c[2] == "quay left" ? Berth::QuayLeft : c[2] == "quay right" ? Berth::QuayRight : Berth::Buoy;
            double best = 15000;
            for (size_t i = 0; i < bases.size(); ++i) if (const double d = std::hypot(bases[i].x - b.x, bases[i].y - b.y); bases[i].port && d < best) best = d, b.base = int(i);
            berths.push_back(std::move(b));
            continue;
        }
        const Size& z = sizeOf(c[2]);
        auto model = uint8_t(std::find(fixtureModels.begin(), fixtureModels.end(), c[2]) - fixtureModels.begin());
        if (model == fixtureModels.size()) { if (model == 255) continue; fixtureModels.push_back(c[2]); }
        if (c[0] == "single") { fixtures.push_back({xy[0], xy[1], turn, z.x, z.y, model, uint8_t(z.on)}); continue; }
        // Quays stand with their middle inland of the line, everything else upon it.
        const bool quay = c[2].starts_with("Quay");
        Shore s{{}, quay, 1e18, 1e18, -1e18, -1e18};
        s.xy = xy;
        for (size_t i = 0; i < xy.size(); i += 2) s.x0 = std::min(s.x0, xy[i]), s.x1 = std::max(s.x1, xy[i]), s.y0 = std::min(s.y0, xy[i + 1]), s.y1 = std::max(s.y1, xy[i + 1]);
        shores_.push_back(std::move(s));
        for (size_t i = 0; i + 3 < xy.size(); i += 2) {
            const double dx = xy[i + 2] - xy[i], dy = xy[i + 3] - xy[i + 1], len = std::hypot(dx, dy);
            if (len < 2) continue;
            const int n = std::max(1, int(std::lround(len / z.x)));
            const double in = quay ? z.y / 2 : 0;
            for (int k = 0; k < n; ++k) { const double t = (k + 0.5) / n; fixtures.push_back({xy[i] + dx * t - dy / len * in, xy[i + 1] + dy * t + dx / len * in, float(std::atan2(dy, dx)), z.x, z.y, model, uint8_t(z.on)}); }
        }
    }
}

void World::openShores(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    const std::string all(std::istreambuf_iterator<char>(f), {});
    if (all.empty()) return;
    add(all.data(), all.size());
    std::istringstream in(all);
    for (std::string l; std::getline(in, l);) {
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (l.empty() || l[0] == '#' || c.size() < 3 || c[0] == "kind") continue;
        Patch p{c[0] == "water" ? int(Water) : c[0] == "beach" ? int(Bare) : c[0] == "sea" ? int(kOpenSea) : c[0] == "river" ? int(kRiverPort) : c[0] == "yard" ? int(Built) : int(Grass), {}, 1e18, 1e18, -1e18, -1e18};
        for (const char* s = c[2].c_str(); *s;) {
            char* e;
            const double lon = std::strtod(s, &e), lat = std::strtod(e, &e);
            if (e == s) break;
            double x, y;
            project(chart, lon, lat, x, y), p.xy.push_back(x), p.xy.push_back(y);
            p.x0 = std::min(p.x0, x), p.x1 = std::max(p.x1, x), p.y0 = std::min(p.y0, y), p.y1 = std::max(p.y1, y);
            s = *e == ';' ? e + 1 : e;
        }
        if (p.xy.size() >= 6) patches_.push_back(std::move(p));
    }
}

void World::openDepth(const std::string& path) {
    const std::vector<uint8_t> b = chart ? readFar(path) : readWhole(path);
    if (b.size() < 16 || std::memcmp(b.data(), "WW2DEEP1", 8)) return;
    uint32_t side;
    std::memcpy(&side, b.data() + 8, 4);
    if (side > 8192) return;
    deep_.resize(size_t(side) * side);
    if (ZSTD_decompress(deep_.data(), deep_.size(), b.data() + 16, b.size() - 16) != deep_.size()) deep_.clear();
    else deepSide_ = side;
}

}
