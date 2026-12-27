#include "territory.hpp"
using namespace campaign;

int main() {
    std::vector<Nation> countries(4);
    countries[1].friends.add(2);
    countries[1].foes.add(3);
    countries[2].foes.add(3);
    countries[3].foes.add(1);
    countries[2].start = 100;
    const int war[] = {3, 2, 1};
    std::vector<uint8_t> cells(10, 3);
    Territory board{10, 1, cells, countries, war};
    cells[5] = 2;
    if (board.recipient(0, 1, 3) != 1 || board.recipient(0, 1, 2) != 2) return 1;
    if (board.recipient(1, 1, 3) != 2 || board.recipient(1, 1, 1) != 1) return 2;
    std::vector<Unit> troops(2);
    troops[0].state = State::Away;
    troops[0].nation = 1;
    troops[0].cell = 0;
    troops[1].nation = 3;
    troops[1].cell = 0;
    std::vector<std::vector<int>> stacks{{0, 1}};
    auto capture = [&](int cell, uint8_t n) { cells[size_t(cell)] = n; };
    auto claims = board.occupation({}, troops, stacks, capture);
    if (!claims.empty()) return 3;
    stacks[0].pop_back();
    for (int i = 1; i <= Campaign::kClaim; ++i) {
        claims = board.occupation(claims, troops, stacks, capture);
        if (cells[0] != (i < Campaign::kClaim ? 3 : 1)) return 4;
    }
    if (claims.size() != 1 || claims[0].hours != -Campaign::kClaim) return 5;
    for (int i = 0; i < Campaign::kClaim; ++i) claims = board.occupation(claims, troops, {}, capture);
    if (!claims.empty()) return 6;
    countries[2].dead = 97;
    std::vector<Toll> ledger;
    recordLosses(9, countries, war, ledger);
    if (ledger.size() != 3 || ledger[0].nation != 3 || ledger[1].dead != 97 || ledger[2].day != 9) return 7;
    std::vector<Type> types(3);
    for (auto& t : types) t.nation = 1;
    types[1].kind = types[2].kind = Type::Fortress;
    if (garrisonType(types, 1) != 1 || garrisonType(types, 2) != -1) return 8;

    Ground land;
    land.w = 10;
    land.h = 1;
    land.land.resize(10, 1);
    std::vector<int16_t> slots;
    std::vector<int> occupied;
    std::vector<Paged<uint8_t>> threats(4);
    PositionIndex index{land, countries, war, slots, occupied, stacks, threats};
    troops[0].state = State::Ready;
    troops[1].nation = 1;
    troops[1].cell = 8;
    index.rebuild(troops);
    if (threats[3][0] != 1 || threats[3][1] != 1 || threats[3][2]) return 9;
    index.move(0, troops[0], 8);
    if (stacks[size_t(slots[8])] != std::vector<int>{0, 1} || threats[3][1] || threats[3][9] != 2) return 10;
    index.rebuild(troops);
    if (occupied.size() != 1 || threats[3][9] != 2 || slots[0] != -1) return 11;
    index.move(1, troops[1], -1);
    if (troops[1].cell != 8 || threats[3][8] != 1) return 12;
}
