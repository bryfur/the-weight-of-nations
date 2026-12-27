#include "operations.hpp"
#include "quiet.hpp"
#include <cstdio>
#include <sstream>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #x); return 1; } } while (false)

int main() {
    using namespace campaign;
    using Member = ui::Operations::Member;
    Campaign c;
    auto ground = std::make_shared<Ground>();
    ground->land.resize(4);
    c.ground = ground;
    c.hour = 12;
    c.nations.resize(3);
    c.owner = {1, 1, 2, 2};
    c.hqs.resize(2);
    for (auto& q : c.hqs) {
        q.nation = 1;
        q.total = 20;
        q.held = true;
        q.order.stance = Stance::Attack;
        q.order.objective = 2;
        q.running = q.order;
        q.runs = true;
    }
    auto& first = c.hqs[0];
    auto& second = c.hqs[1];
    second.order.objective = 3;
    ui::Operations ops;
    ops.sign(c, {{0, first.order}, {1, second.order}});
    CHECK(ops.next() == 2);
    first.phase = Hq::Stands;
    first.orderIn = 1;
    ui::Quiet normal, decisions;
    normal.begin(c, 1);
    decisions.begin(c, 1);
    ops.update(c, 1);
    CHECK(ops.book.front().count(Member::Active) == 2);
    first.orderIn = -1;
    ++c.hour;
    CHECK(normal.hour(c).kind == ui::Quiet::Arrived);
    CHECK(!decisions.hour(c, true));
    first.total += 17;
    second.prepared = true;
    second.plan_ = second.order;
    second.held = false;
    ops.update(c, 1);
    CHECK(ops.book.front().count(Member::Blocked) == 1);
    CHECK(ops.book.front().count(Member::Active) == 1);
    std::stringstream file;
    ops.write(file);
    std::string key;
    file >> key;
    CHECK(key == "operation1");
    ui::Operations loaded;
    loaded.read(file, c, 1);
    CHECK(loaded.book.size() == 1 && loaded.book.front().members[0].loss == 17);
    first.held = false;
    c.owner[2] = 1;
    loaded.update(c, 1);
    loaded.sign(c, {{1, second.order}});
    CHECK(!loaded.book.front().live());
    CHECK(loaded.book.front().count(Member::Reached) == 1);
    CHECK(loaded.book.front().count(Member::Replaced) == 1);
    for (const char* line : {"3 0 1 -1 1 0 0 0", "3 0 1 0 9 0 0 0", "3 0 2 1 1", "3 0 1 0 1 0 0 6"}) {
        std::istringstream bad(line);
        loaded.read(bad, c, 1);
        CHECK(loaded.next() == 3);
    }
    second.prepared = false;
    second.leave = Hq::ByCourse;
    second.chosen.plan = Hq::Drive;
    second.chosen.objective = 3;
    second.cost = 11;
    loaded.approve(c, 1);
    loaded.update(c, 1);
    CHECK(loaded.book.back().members.front().loss == 11);
    second.leave = Hq::Unsaid;
    second.held = true;
    second.orderIn = 2;
    loaded.sign(c, {{1, second.order}});
    loaded.update(c, 1);
    CHECK(loaded.book.back().members.front().loss == 0);
    second.orderIn = -1;
    second.total = 3;
    loaded.update(c, 1);
    CHECK(loaded.book.back().members.front().loss == 3);
    return 0;
}
