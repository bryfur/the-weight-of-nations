#pragma once
#include "spot.hpp"
#include "campaign/campaign.hpp"
namespace ui {
using strategikon::orders::Stroke, strategikon::orders::Corps, strategikon::orders::Piece, strategikon::orders::Field;
using strategikon::orders::length, strategikon::orders::along, strategikon::orders::part, strategikon::orders::corners;
using strategikon::orders::thin, strategikon::orders::smooth, strategikon::orders::snap, strategikon::orders::cut;
using strategikon::orders::ashore, strategikon::orders::squares, strategikon::orders::meant;
// A share of the goal line as an order to its army: the middle enemy square of it, and between which boundaries. `left` and `right`: where those begin, by our troops.
inline campaign::Directive attack(const std::vector<Spot>& p, const Piece& k, const Corps& who, Spot first, Spot last, const Field& f) {
    campaign::Directive d;
    d.stance = campaign::Stance::Attack;
    const double mid = (k.from + k.to) / 2, half = (k.to - k.from) / 2;
    for (double off = 0; off <= half && d.objective < 0; off += 1000) for (double s : {-1.0, 1.0}) if (const int c = f.square(along(p, mid + s * off)); c >= 0 && f.enemy(c)) { d.objective = c; break; }
    if (d.objective < 0 || k.to - k.from < 16e3) return d;
    const Spot a = along(p, k.from), b = along(p, k.to), o = f.middle(d.objective);
    const double vx = o.x - who.at.x, vy = o.y - who.at.y;
    const bool leftFirst = vx * (a.y - b.y) - vy * (a.x - b.x) > 0;             // whether the stroke runs from the attacker's left to his right
    for (int side = 0; side < 2; ++side) {
        const bool one = (side == 0) == leftFirst;
        const int from = f.any(one ? first : last), to = f.any(one ? a : b);
        if (from >= 0 && to >= 0 && from != to) (side ? d.right : d.left) = {from, to};
    }
    return d;
}
// The flank of an army on the side of one end of the stroke, across the way to its goal; or the middle between it and its neighbour there.
inline Spot flank(const Corps& c, const Corps* next, Spot end, Spot goal) {
    if (next) return {(c.at.x + next->at.x) / 2, (c.at.y + next->at.y) / 2};
    const double vx = goal.x - c.at.x, vy = goal.y - c.at.y, l = std::hypot(vx, vy) + 1, side = vx * (end.y - c.at.y) - vy * (end.x - c.at.x) > 0 ? 1 : -1;
    const double w = std::max(c.wide, 24e3) / 2;
    return {c.at.x - vy / l * side * w, c.at.y + vx / l * side * w};
}
// The painted way as an order: the places on it where it bends, and its end. Ground that is ours needs no taking.
inline campaign::Directive way(const std::vector<Spot>& p, const Field& f) {
    campaign::Directive d;
    d.stance = campaign::Stance::Attack;
    const std::vector<int32_t> all = squares(p, f);
    std::vector<Spot> at;
    for (int32_t c : all) at.push_back(f.middle(c));
    size_t end = all.size();
    while (end > 0 && !f.enemy(all[end - 1])) --end;
    if (!end) return d;
    d.objective = all[--end];
    at.resize(end + 1);
    for (size_t i : corners(at, 9000)) if (i && i < end && f.enemy(all[i])) {
        const Spot q = at[i], last = d.axis.empty() ? Spot{1e18, 1e18} : f.middle(d.axis.back());
        if (std::hypot(q.x - last.x, q.y - last.y) >= 24e3 && std::hypot(q.x - at.back().x, q.y - at.back().y) >= 24e3) d.axis.push_back(all[i]);
    }
    return d;
}
inline campaign::Directive hold(const std::vector<Spot>& p, const Piece& k, const Field& f, campaign::Stance s = campaign::Stance::Hold) {
    campaign::Directive d;
    d.stance = s;
    std::vector<int32_t> all = squares(part(p, k.from, k.to), f);
    if (std::any_of(all.begin(), all.end(), [&](int32_t c) { return f.free(c); })) std::erase_if(all, [&](int32_t c) { return !f.free(c); });        // a corner of somebody else's land in between is passed by
    std::vector<Spot> at;
    for (int32_t c : all) at.push_back(f.middle(c));
    for (size_t i : corners(at, 6000)) d.line.push_back(all[i]);
    return d;
}
}  // namespace ui
