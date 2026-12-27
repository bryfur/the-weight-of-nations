#include "territory.hpp"

namespace campaign {
std::vector<int>& PositionIndex::at(int cell) {
    int16_t& slot = slots[size_t(cell)];
    if (slot < 0) {
        slot = int16_t(occupied.size());
        occupied.push_back(cell);
        if (stacks.size() < occupied.size()) stacks.emplace_back();
    }
    return stacks[size_t(slot)];
}

void PositionIndex::mark(const Unit& unit, int by) {
    for (int o : participants) if (nations[unit.nation].foes.has(o)) {
        auto& field = threats[size_t(o)];
        auto adjust = [&](int cell) {
            auto& value = field.at(size_t(cell));
            value = uint8_t(value + by);
        };
        adjust(unit.cell);
        for (int d = 0; d < 8; ++d) if (int q = ground.step(unit.cell, d); q >= 0) adjust(q);
    }
}

void PositionIndex::rebuild(std::span<const Unit> units) {
    if (slots.size() != ground.size()) {
        slots.assign(ground.size(), -1);
        stacks.clear();
    } else {
        for (int c : occupied) slots[size_t(c)] = -1;
        for (auto& stack : stacks) stack.clear();
    }
    occupied.clear();
    for (int n : participants) threats[size_t(n)].assign(ground.size());
    for (size_t i = 0; i < units.size(); ++i) if (units[i].inField()) {
        at(units[i].cell).push_back(int(i));
        mark(units[i], 1);
    }
}

void PositionIndex::move(int id, Unit& unit, int cell) {
    const auto old = slots[size_t(unit.cell)];
    if (old >= 0) {
        auto& stack = stacks[size_t(old)];
        if (auto it = std::find(stack.begin(), stack.end(), id); it != stack.end()) {
            stack.erase(it);
            mark(unit, -1);
        }
    }
    if (cell < 0) return; // Off the board. Preserve the unit's last location.
    unit.cell = cell;
    auto& stack = at(cell);
    stack.insert(std::lower_bound(stack.begin(), stack.end(), id), id);
    mark(unit, 1);
}

bool Territory::near(int cell, int nation) const {
    const int cx = cell % width, cy = cell / width;
    for (int y = std::max(0, cy - 4); y <= std::min(height - 1, cy + 4); ++y)
        for (int x = std::max(0, cx - 4); x <= std::min(width - 1, cx + 4); ++x)
            if (owners[size_t(y * width + x)] == nation) return true;
    return false;
}

uint8_t Territory::recipient(int cell, uint8_t liberator, uint8_t legal) const {
    if (allied(liberator, legal)) return legal;
    uint8_t to = liberator;
    for (int m : participants) {
        const auto& partner = nations[size_t(m)];
        if (allied(liberator, uint8_t(m)) && partner.foes.has(owners[size_t(cell)])
            && partner.start > nations[to].start && near(cell, m)) to = uint8_t(m);
    }
    return to;
}

std::vector<Territory::Claim> Territory::occupation(std::span<const Claim> previous,
        std::span<const Unit> troops, std::span<const std::vector<int>> stacks,
        const std::function<void(int, uint8_t)>& capture) const {
    std::vector<Claim> now;
    for (const auto& stack : stacks) {
        const Unit* first = nullptr;
        for (int i : stack) {
            const Unit& u = troops[size_t(i)];
            if (u.state == State::Away && nations[u.nation].foes.has(owners[size_t(u.cell)])) {
                first = &u;
                break;
            }
        }
        if (!first || std::any_of(stack.begin(), stack.end(), [&](int i) {
            return nations[troops[size_t(i)].nation].foes.has(first->nation);
        })) continue;
        Claim next{first->cell, first->nation, 1};
        for (const Claim& old : previous)
            if (old.cell == next.cell && old.hours > 0 && allied(old.nation, next.nation))
                next.hours = int16_t(old.hours + 1);
        // Later stacks observe transfers immediately, in simulation order.
        if (next.hours >= Campaign::kClaim) {
            capture(next.cell, next.nation);
            next.hours = -Campaign::kClaim;
        }
        now.push_back(next);
    }
    for (const Claim& old : previous)
        if (old.hours < -1 && std::none_of(now.begin(), now.end(), [&](const Claim& c) { return c.cell == old.cell; }))
            now.push_back({old.cell, old.nation, int16_t(old.hours + 1)});
    return now;
}

int garrisonType(std::span<const Type> types, uint8_t nation) {
    int fallback = -1;
    for (size_t i = 0; i < types.size(); ++i) {
        if (types[i].nation != nation) continue;
        if (types[i].kind == Type::Fortress) return int(i);
        if (fallback < 0) fallback = int(i);
    }
    return fallback;
}

void recordLosses(int day, std::span<const Nation> nations, std::span<const int> participants,
                  std::vector<Toll>& ledger) {
    for (int n : participants) {
        const Nation& k = nations[size_t(n)];
        ledger.push_back({day, uint8_t(n), k.dead, k.prisoners, k.interned, k.scattered, k.tanksLost, k.planesLost});
    }
}
}
