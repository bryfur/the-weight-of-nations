#pragma once
#include "nation/industry.hpp"

namespace ui::staff {
// Use the same persistent overrides as the economic desks. Clearing one
// restores the underlying national plan, including later policy decisions.
inline bool focused(const nation::Economy& e, nation::Programme p) {
    return e.leaning("urgent") && e.policy.urgent == (1 << p);
}
inline void focus(nation::Economy& e, nation::Programme p) {
    const bool clear = focused(e, p);
    e.lean("urgent", clear ? 0 : 1, 0, 1 << p);
}

inline constexpr const char* supplies[nation::kFronts] = {
    "front.east", "front.west", "front.north", "front.south", "front.home"
};
inline void supply(nation::Economy& e, int f) {
    const int step = e.leaning(supplies[f]);
    if (step == 4) e.lean(supplies[f], 0, 0);
    else if (!step && e.policy.front[f]) e.lean(supplies[f], 4, 133);
}
}
