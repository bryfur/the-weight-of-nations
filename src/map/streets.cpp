// Streets of 1939 laid over those of europe.net (data/map/streets_1939.tsv, made by tools/map/streets.py): what is of today goes, what was there comes.
// Each square of europe.net is mended once, when it is read, so everybody who asks for roads gets the same ones.
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>

namespace map {
constexpr double kSlope = 1500;          // metres over which rails climb to a bridge, 1 in 200
void World::openStreets(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    const std::string all(std::istreambuf_iterator<char>(f), {});
    if (all.empty()) return;                                    // not in sum(): what is kept beside the map knows no streets, and the table changes more often than the map
    std::istringstream in(all);
    uint32_t id = 0xE0000000u;                                  // europe.net counts from below
    for (std::string l; std::getline(in, l);) {
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (l.empty() || l[0] == '#' || c.size() < 7 || c[0] == "kind") continue;
        Mend m;
        m.what = c[0] == "clear" ? Mend::Clear : c[0] == "gone" ? Mend::Gone : c[0] == "bridge" ? Mend::Span : c[0] == "railbridge" ? Mend::Rails : Mend::New;
        m.line.kind = Road, m.line.cls = uint8_t(std::clamp(std::atoi(c[2].c_str()), 0, int(RoadClass::Count) - 1)), m.line.surface = uint8_t(std::clamp(std::atoi(c[3].c_str()), 0, int(Surface::Count) - 1));
        m.line.width = std::strtof(c[4].c_str(), nullptr), m.line.town = uint8_t(std::clamp(std::atoi(c[5].c_str()), 0, 5)), m.line.id = id++;
        m.line.flags = m.what == Mend::Span ? kBridge : m.line.town ? kFrontage : 0;
        for (const char* p = c[6].c_str(); *p;) {
            char* e;
            const double lon = std::strtod(p, &e), lat = std::strtod(e, &e);
            if (e == p) break;
            double x, y;
            project(chart, lon, lat, x, y), m.line.xy.push_back(x), m.line.xy.push_back(y);
            p = *e == ';' ? e + 1 : e;
        }
        if (m.line.size() < (m.what == Mend::Clear ? 3u : 2u)) continue;
        for (size_t i = 0; i < m.line.size(); ++i) m.x0 = std::min(m.x0, m.line.xy[2 * i]), m.x1 = std::max(m.x1, m.line.xy[2 * i]), m.y0 = std::min(m.y0, m.line.xy[2 * i + 1]), m.y1 = std::max(m.y1, m.line.xy[2 * i + 1]);
        if (int y, q; c.size() > 11 && std::sscanf(c[11].c_str(), "%d-%d", &y, &q) == 2) m.line.opened = uint8_t(std::clamp((y - 1933) * 4 + (q - 1) / 3 + 1, 0, 255));
        if (m.what >= Mend::Span) {                             // how many spans, and how high above the sea the deck lies
            const auto& p = m.line.xy;
            const size_t n = p.size();
            m.deck = c.size() > 9 ? std::strtof(c[9].c_str(), nullptr) : 0;
            Landmark k;
            k.name = c[1], k.bridge = true, k.x = (p[0] + p[n - 2]) / 2, k.y = (p[1] + p[n - 1]) / 2, k.length = float(std::hypot(p[n - 2] - p[0], p[n - 1] - p[1]));
            k.height = c.size() > 10 && c[10] == "timber";       // which kind: see World::shape()
            k.spans = c.size() > 8 ? std::atoi(c[8].c_str()) : 0, k.clear = m.deck, k.depth = m.what == Mend::Rails;
            spans_.push_back(std::move(k));
        }
        const double r = m.what == Mend::Gone ? m.line.width : m.what == Mend::Rails ? kSlope : 0;
        m.x0 -= r, m.y0 -= r, m.x1 += r, m.y1 += r;
        mends_.push_back(std::move(m));
    }
}
}
