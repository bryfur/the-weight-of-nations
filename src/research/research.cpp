#include "research/research.hpp"
namespace research {
// What his staff would begin, and why: his weapons beside those of whoever is no friend, as far as he has heard of them.
std::vector<Proposal> Research::proposals() const {
    std::vector<Proposal> out;
    if (led < 0) return out;
    const int c = led;
    auto open = [&](int p) { const Can k = can(c, p); const Run* r = run(c, p); return k == Can::Begin || k == Can::Teams || (r && !r->teams && span(c, p).last > day_ + 200); };       // also one the ministries are at: a team brings it sooner
    auto taken = [&](int p) { return std::any_of(out.begin(), out.end(), [&](auto& q) { return q.programme == p; }); };
    // The one that does it soonest.
    auto pick = [&](Key k, int least, std::initializer_list<int> fields) {
        int best = -1, soon = 1 << 30;
        for (int p = 0; p < int(data->programmes.size()); ++p) if (open(p) && !taken(p) && std::find(fields.begin(), fields.end(), int(data->programmes[size_t(p)].field)) != fields.end() && does(facts(c, p), k) >= least && (k != Speed || std::any_of(data->programmes[size_t(p)].gives.begin(), data->programmes[size_t(p)].gives.end(), [](auto& g) { return g.what == Fighter; })))
            if (const Span s = span(c, p, run(c, p) ? 1 : 0); s.last < soon) soon = s.last, best = p;
        return best;
    };
    auto among = [&](std::initializer_list<const char*> ids) { for (const char* id : ids) if (const int p = data->programme(id); p >= 0 && open(p) && !taken(p)) return p; return -1; };
    // The strongest of the others in one thing.
    auto theirs = [&](Key k, int field, int& whose, int& by) {
        int most = 0;
        for (int o = 0; o < int(desks_.size()); ++o) if (o != c && !friends(c, o) && !data->countries[size_t(o)].away && !(size_t(o) < world_.of.size() && world_.of[size_t(o)].gone))
            if (const int p = best(o, k, field, true); p >= 0) if (const int v = does(facts(o, p), k); v > most) most = v, whose = o, by = p;
        return most;
    };
    auto mine = [&](Key k, int field) { const int p = best(c, k, field); return p < 0 ? 0 : does(facts(c, p), k); };
    // Somebody of his is at it already.
    auto answered = [&](Key k, int least) { return std::any_of(at(c).runs.begin(), at(c).runs.end(), [&](auto& r) { return r.teams && does(facts(c, r.programme), k) >= least; }); };
    // A country at peace whose people go hungry has other cares than the armour of somebody else's tanks: what brings the bread, what hunger brings, and what everything runs on.
    if (const World::Side s = size_t(c) < world_.of.size() ? world_.of[size_t(c)] : World::Side{}; !s.foes) {
        if (s.bread < 90) if (const int p = among({"lorry"}); p >= 0) out.push_back({p, Proposal::Bread, s.bread, 0, -1, -1});
        if (s.petrol < 150) if (const int p = among({"coalpetrol"}); p >= 0) out.push_back({p, Proposal::Petrol, s.petrol, 0, -1, -1});
        if (s.bread < 90) if (const int p = among({"louse"}); p >= 0) out.push_back({p, Proposal::Lice, s.bread, 0, -1, -1});
        if (out.size() >= 3) return out;
    }
    int whose = -1, by = -1;
    if (const int front = theirs(Front, Tanks, whose, by), ours = std::max(mine(Pierces, Guns), mine(Pierces, Tanks)); front > ours && !answered(Pierces, ours + 5))
        if (int p = pick(Pierces, front, {Guns, Tanks}); p >= 0 || ((p = pick(Pierces, ours + 5, {Guns, Tanks})) >= 0 && facts(c, p).pierce[0] >= front)) out.push_back({p, Proposal::Pierce, front, ours, whose, by});
    if (const int v = theirs(Pierces, -1, whose, by), ours = mine(Front, Tanks); v > ours && !answered(Front, ours + 5))
        if (int p = pick(Front, v, {Tanks}); p >= 0 || (p = pick(Front, ours + 5, {Tanks})) >= 0) out.push_back({p, Proposal::Armour, v, ours, whose, by});
    if (const int v = theirs(Speed, Aircraft, whose, by), ours = mine(Speed, Aircraft); v > ours && !answered(Speed, v + 1))
        if (int p = pick(Speed, v + 1, {Aircraft}); p >= 0 || (p = pick(Speed, ours + 10, {Aircraft})) >= 0) out.push_back({p, Proposal::Speed, v, ours, whose, by});
    const int boat = data->programme("oceanboat");
    const std::string& id = data->countries[size_t(c)].id;
    if (id == "GB" || id == "FR" || id == "US") for (int o = 0; o < int(desks_.size()); ++o) if (o != c && !friends(c, o) && has(o, boat)) if (const int p = among({"corvette", "direction", "hedgehog", "escortcarrier", "asdic"}); p >= 0) { out.push_back({p, Proposal::Boats, 0, 0, o, boat}); break; }
    if (const int p = among({"chain"}); p >= 0) for (int o = 0; o < int(desks_.size()); ++o) if (o != c && !friends(c, o)) if (const int q = best(o, Bombs, Aircraft, true); q >= 0) { out.push_back({p, Proposal::Blind, facts(o, q).bombs, 0, o, q}); break; }
    if (const int p = among({"armyradio", "fieldradio"}); p >= 0) out.push_back({p, Proposal::Orders, 0, 0, -1, -1});
    if (const int p = among({"blood", "surgeons", "penicillin"}); p >= 0) out.push_back({p, Proposal::Wounded, 0, 0, -1, -1});
    if (out.size() < 3) {                                       // what the ministries mean to begin next, sooner
        int next = -1;
        for (auto& r : data->rows) if (r.country == c && planned(c, r.programme) >= 0 && open(r.programme) && !taken(r.programme)) { next = r.programme; break; }
        if (next >= 0) out.push_back({next, Proposal::Usual, planned(c, next), 0, -1, -1});
    }
    if (out.size() > 3) out.resize(3);
    return out;
}

}
