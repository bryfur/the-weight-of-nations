#include "map/weather.hpp"
#include "navy/navy.hpp"
#include <bit>
#include <cmath>

namespace navy {
namespace {
constexpr double kHunters = 10;                                 // squadrons on the stations of the Atlantic in September 1939, about
}
void Navy::trade(const Shore& s) {
    tradeRoutes(s);
    if (book->routes.empty()) return;
    // Raiders beyond the map. Graf Spee took nine ships in three months, Deutschland two in two. Who is the weaker on the ocean raids, and the other's squadrons on the stations
    // of the Atlantic look for him: found in one of two hundred days by the ten or so that were there at the start, so by more of them sooner. Ours.
    auto atlantic = [&](int port) { const Port& p = book->ports[size_t(port)]; return p.station && p.at.x < 0; };
    for (int k = 0; k < int(squadrons.size()); ++k) {
        const Squadron& q = squadrons[size_t(k)];
        if (q.station < 0 || !s.war(q.nation) || q.ships.empty() || q.kind > Kind::Cruiser || book->ports[size_t(q.station)].name != "Atlantic Ocean") continue;
        double hunters = 0, mates = 0;
        for (auto& o : squadrons) if (o.station >= 0 && !o.ships.empty() && o.kind <= Kind::Cruiser && atlantic(o.station)) {
            const double w = std::min<int>(3, fit(o)) / 3.0 * (book->ports[size_t(o.station)].name == "Atlantic Ocean" ? 2 : 1);
            if (s.enemies(q.nation, o.nation)) hunters += w; else if (s.allied(q.nation, o.nation)) mates += w;
        }
        if (mates > hunters) continue;                          // it is he who looks for others
        const int i = q.ships[0];
        const float luck = chance(k, 130);
        if (luck < 0.075f / 24) { Merchant m; m.route = 0, m.number = -1 - hour, m.tons = 3000 + int32_t(chance(k, 131) * 5000), m.x = book->ports[size_t(q.station)].at.x, m.y = book->ports[size_t(q.station)].at.y; for (int n = 1; n < here_; ++n) if (book->nations[size_t(n)] == "United Kingdom" && s.enemies(q.nation, uint8_t(n))) m.flag = uint8_t(n); if (m.flag) losses.push_back({hour, m.flag, q.nation, Kind::Merchant, m.tons, -2, uint8_t(Cause::Guns)}), tell(1800, book->ports[size_t(q.station)].at, q.nation, m.flag, 0, ships[size_t(i)].name + " has sunk a ship of " + std::to_string(m.tons / 100 * 100) + " tons in the Atlantic", k, i, true); }
        else if (luck > 1 - float(0.005 * hunters / kHunters) / 24) give(i, State::Sunk, Cause::Guns, 0, book->ports[size_t(q.station)].at, 1800, "caught by hunters in the Atlantic"), tell(1800, book->ports[size_t(q.station)].at, q.nation, 0, 3, ships[size_t(i)].name + " has been caught in the Atlantic and is lost", k, i);
    }
}
}  // namespace navy
