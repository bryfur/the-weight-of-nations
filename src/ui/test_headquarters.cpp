#include "campaign/war.hpp"
#include "map/world.hpp"
#include "debrief.hpp"
#include <cstdlib>
#include "operations.hpp"
#include "quiet.hpp"
#include <cstdio>
#include <sstream>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #x); return 1; } } while (false)

// Optional campaign integration test with the same three commands as operation-test.txt.
static int poland() {
    using namespace campaign;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    std::string error;
    map::World world;
    CHECK(world.open(data + "/europe.map", data + "/europe.vec", error));
    auto base = readGround(world, error);
    CHECK(base);
    auto war = battlefield::begin(world, findFiles("."), *base, {"1939-09-01", "Germany", 0, false}, nullptr, error);
    CHECK(war);
    Campaign& c = *war->campaign;
    c.setWaits(true);
    for (int i = 0; i < 24 && !c.war(c.player); ++i) c.step();
    CHECK(c.war(c.player));
    std::vector<std::pair<int, Directive>> orders;
    for (auto [army, city] : std::vector<std::pair<std::string, std::string>>{
             {"8th Army", "Łódź"}, {"10th Army", "Kielce"}, {"14th Army", "Kraków"}}) {
        int h = -1;
        for (size_t i = 0; i < c.hqs.size(); ++i)
            if (c.hqs[i].nation == c.player && c.hqs[i].name.starts_with(army)) h = int(i);
        Directive d;
        d.stance = Stance::Attack;
        d.price = Directive::Steady;
        d.begins = c.hour + 12;
        for (auto& t : c.ground->cities) if (t.name == city) d.objective = t.cell;
        CHECK(h >= 0 && d.objective >= 0);
        CHECK(c.direct(h, d));
        orders.push_back({h, d});
    }
    ui::Operations ops;
    ops.sign(c, orders);
    CHECK(ops.book.size() == 1 && ops.book.front().members.size() == 3);
    int reports = 0;
    bool forecast = false;
    for (int i = 0; i < 14 * 24 && ops.book.front().live(); ++i) {
        c.step();
        reports += int(ops.update(c, c.player).size());
        for (auto& a : ops.book.front().members) forecast |= a.expected >= 0;
    }
    CHECK(forecast);
    CHECK(ops.book.front().count(ui::Operations::Member::Reached) == 3);
    CHECK(ops.book.front().losses() > 0);
    std::stringstream archive;
    ops.write(archive);
    ui::Operations restored;
    std::string key;
    archive >> key;
    CHECK(key == "operation2");
    restored.read(archive, c, c.player, true);
    CHECK(restored.book.size() == 1 && restored.update(c, c.player).empty());
    CHECK(ui::debrief::summary(restored.book.front()) == ui::debrief::summary(ops.book.front()));
    CHECK(ops.update(c, c.player).empty());
    CHECK(reports == 1 && ops.book.front().finished() >= ops.book.front().start);
    std::puts(ui::debrief::summary(ops.book.front()).c_str());
    return 0;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--poland") return poland();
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
    first.by = 36, first.reckoned = 50, first.ended = Hq::Dry;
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
    CHECK(key == "operation2");
    ui::Operations loaded;
    loaded.read(file, c, 1, true);
    CHECK(loaded.book.size() == 1 && loaded.book.front().members[0].loss == 17);
    CHECK(loaded.book.front().members[0].setback == Hq::Dry);
    CHECK(loaded.book.front().members[0].expectedLoss == 30);
    first.held = false;
    c.owner[2] = 1;
    loaded.update(c, 1);
    loaded.sign(c, {{1, second.order}});
    CHECK(!loaded.book.front().live());
    CHECK(loaded.book.front().finished() == c.hour);
    CHECK(ui::debrief::summary(loaded.book.front()) == "1/2 secured, 17 lost in 1 h");
    CHECK(ui::debrief::outcome(loaded.book.front()) == "Partial success");
    CHECK(ui::debrief::timing(loaded.book.front().members[0], 100) == "23 h early");
    ui::Operations legacy;
    std::istringstream old("1 12 1 0 2 0 17 2");
    legacy.read(old, c, 1);
    CHECK(legacy.book.size() == 1 && legacy.book.front().finished() == -1);
    std::istringstream future("2 12 1 0 2 0 17 2 100 36 30 3");
    legacy.read(future, c, 1, true);
    CHECK(legacy.next() == 2);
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
    second.running = second.order;
    second.total = 3;
    loaded.update(c, 1);
    CHECK(loaded.book.back().members.front().loss == 3);
    return 0;
}
