#pragma once
#include "quiet.hpp"

namespace ui::field {
using campaign::Campaign;
using campaign::Event;
using campaign::Hq;

inline const char* request(const Hq& q) {
    switch (matterOf(q)) {
    case Matter::ShutIn: return "Cut off";
    case Matter::FlankBare: return "Exposed flank";
    case Matter::WayOpen: return "Breakthrough";
    case Matter::AttackStands: return "Attack stopped";
    case Matter::HeldUp: return "Advance stalled";
    case Matter::PocketBeside: return "Opportunity";
    default: return q.wants == Hq::Reached ? "Objective reached" : "";
    }
}

// The watch is reconstructed from reports, including ones already read.
// Never use an enemy's actual orders to decide whether a warning is credible.
struct Watch {
    const Event* latest;
    Matter kind;
    int reports = 1;
    bool warning() const { return kind == Matter::Gathering; }
    const char* title() const {
        if (warning()) return reports > 1 ? "Repeated warning" : "Possible attack";
        return kind == Matter::ThinPlace ? "Weak point" : "Patrol report";
    }
};

struct Dispatch {
    std::vector<Watch> watch;
    std::vector<const Event*> headlines;
    int gained = 0, lost = 0, warnings = 0;

    Dispatch(const Campaign& c, uint8_t me) {
        std::set<int> towns;
        for (auto i = c.events.rbegin(); i != c.events.rend(); ++i) {
            const Event& e = *i;
            const int age = c.hour - e.hour;
            if (age >= 7 * 24) break;
            if (age < 0 || !c.hears(me, e)) continue;
            if (e.what == Event::Line && e.nation == me && e.weight >= 2 && age < 6 * 24 &&
                size_t(e.cell) < c.owner.size()) {
                const Matter kind = fromTheLine(e.text);
                if (kind != Matter::Gathering && kind != Matter::ThinPlace && kind != Matter::PatrolNews) continue;
                if (kind == Matter::ThinPlace && !c.enemies(me, c.owner[size_t(e.cell)])) continue;
                if (e.hq >= 0 && (size_t(e.hq) >= c.hqs.size() || c.hqs[size_t(e.hq)].nation != me)) continue;
                auto same = std::find_if(watch.begin(), watch.end(), [&](const Watch& w) {
                    return w.kind == kind && (e.hq >= 0 ? w.latest->hq == e.hq : w.latest->hq < 0 && w.latest->cell == e.cell);
                });
                if (same != watch.end()) ++same->reports;
                else {
                    watch.push_back({&e, kind});
                    warnings += kind == Matter::Gathering;
                }
                continue;
            }
            // Count the last reported change in each town once, even if it changed hands repeatedly.
            if (e.what == Event::TownFalls) {
                if (size_t(e.cell) >= c.owner.size() || !towns.insert(e.cell).second) continue;
                if (e.nation == me) ++gained;
                else if (e.other == me) ++lost;
                else continue;
            } else if (e.what == Event::Word) {
                if (e.other != me && e.nation != me) continue;
            } else if (e.what != Event::Fallen && e.what != Event::Freed && e.what != Event::Broken &&
                       !(e.what == Event::War && (e.nation == me || e.other == me))) continue;
            if (headlines.size() < 8) headlines.push_back(&e);
        }
        std::stable_partition(watch.begin(), watch.end(), [](const Watch& w) { return w.warning(); });
    }
};

inline int strength(const Campaign::Counsel& counsel) {
    int total = 0;
    for (auto& m : counsel.moves) total += int(m.units.size());
    return total;
}

// A report is a proposal for specific formations. Never approve a newer
// proposal through a button drawn for an older one.
inline bool approve(Campaign& c, int said) {
    if (!c.asksLeave() || said != c.counsel.said) return false;
    c.heed();
    return true;
}
} // namespace ui::field
