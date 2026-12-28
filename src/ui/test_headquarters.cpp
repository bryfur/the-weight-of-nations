#include "campaign/war.hpp"
#include "map/world.hpp"
#include "debrief.hpp"
#include "field.hpp"
#include "staff.hpp"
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

static int transfers() {
    using namespace campaign;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    std::string error;
    map::World world;
    CHECK(world.open(data + "/europe.map", data + "/europe.vec", error));
    auto base = readGround(world, error);
    CHECK(base);
    Campaign c;
    std::vector<std::string> notes;
    CHECK(readStart(findFiles("."), world, base, c, error, notes, "1939-09-01", "France"));
    c.setCalm(true);
    c.setWaits(true);
    for (int h = 0; h < 60 * 24 && !c.asksLeave(); ++h) c.step();
    CHECK(c.asksLeave());
    const int said = c.counsel.said, strength = ui::field::strength(c.counsel);
    CHECK(strength > 0 && !ui::field::approve(c, said - 1));
    CHECK(c.asksLeave() && ui::field::strength(c.counsel) == strength);
    auto* home = c.books(c.player);
    CHECK(home && home->economy.data);
    auto& e = home->economy;
    const auto original = e.policy.urgent;
    const auto east = e.policy.front[nation::East];
    CHECK(east > 0);
    const auto regular = nation::conference(e, e.policy);
    ui::staff::focus(e, nation::UrgentPlanes);
    CHECK(ui::staff::focused(e, nation::UrgentPlanes));
    ui::staff::focus(e, nation::UrgentTanks);
    CHECK(!ui::staff::focused(e, nation::UrgentPlanes));
    const auto tanks = nation::conference(e, e.policy);
    CHECK(tanks.gets[nation::ForTanks] > regular.gets[nation::ForTanks]);
    CHECK(tanks.gets[nation::ForPlanes] < regular.gets[nation::ForPlanes]);
    ui::staff::supply(e, nation::East);
    CHECK(e.policy.front[nation::East] > east);
    {
        auto open = e, closed = e;
        nation::Demand blocked;
        blocked.unavailable[nation::AmmoShop] = 2 * e.shopFloor(nation::AmmoShop);
        open.day({}), closed.day(blocked);
        CHECK(open.now().steelCould[nation::ForAmmo] > closed.now().steelCould[nation::ForAmmo]);
        CHECK(open.shopFloor(nation::AmmoShop) == closed.shopFloor(nation::AmmoShop));
        const auto stopped = closed.now().steelCould[nation::ForAmmo];
        closed.day({});
        CHECK(closed.now().steelCould[nation::ForAmmo] > stopped);
    }
    const auto towns = c.depots(c.player);
    CHECK(towns.size() > 2);
    nation::Work factory, division;
    factory.kind = nation::Work::Floor, factory.what = nation::TankShop, factory.amount = 100;
    division.kind = nation::Work::Raise, division.what = e.data->type("infantry");
    CHECK(division.what >= 0);
    factory.place = division.place = int(c.owner.size());
    CHECK(c.build(c.player, factory) < 0 && c.build(c.player, division) < 0);
    factory.place = towns[1], division.place = towns[2];
    const int factoryId = c.build(c.player, factory), divisionId = c.build(c.player, division);
    CHECK(factoryId > 0 && divisionId > 0);
    const auto save = c.save();
    CHECK(c.load(save));
    CHECK(c.asksLeave() && ui::field::strength(c.counsel) == strength);
    auto& loaded = c.books(c.player)->economy;
    auto located = [&](int id, int cell) {
        return std::any_of(loaded.works().begin(), loaded.works().end(), [&](const auto& w) { return w.id == id && w.place == cell; });
    };
    CHECK(located(factoryId, towns[1]) && located(divisionId, towns[2]));
    CHECK(ui::staff::focused(loaded, nation::UrgentTanks));
    CHECK(loaded.policy.front[nation::East] > east);
    ui::staff::focus(loaded, nation::UrgentTanks);
    ui::staff::supply(loaded, nation::East);
    CHECK(loaded.policy.urgent == original && loaded.policy.front[nation::East] == east);
    CHECK(ui::field::approve(c, said));
    CHECK(!ui::field::approve(c, said));
    CHECK(c.counsel.agreed == c.hour && !c.asksLeave());
    c.owner[size_t(towns[1])] = 0;
    for (int h = 0; h < 25; ++h) c.step();
    CHECK(!located(factoryId, towns[1]) && located(divisionId, towns[2]));
    std::printf("France authorized %d units after reload, once.\n", strength);
    return 0;
}

static int reports() {
    using namespace campaign;
    Campaign c;
    c.hour = 200;
    c.nations.resize(3);
    c.nations[1].foes.add(2);
    c.owner = {1, 2, 2};
    c.hqs.resize(2);
    c.hqs[0].nation = 1;
    c.hqs[1].nation = 2;
    auto line = [&](int hour, int hq, int cell, const std::string& text) {
        Event e;
        e.hour = hour, e.what = Event::Line, e.nation = 1, e.hq = hq, e.cell = cell;
        e.secret = true, e.weight = 2, e.text = text;
        c.events.push_back(e);
    };
    line(56, -1, 2, "An attack may come");
    line(180, 0, 0, "An attack may come");
    line(181, 0, 0, "The enemy patrols. An attack may come");
    line(182, 1, 1, "An attack may come");
    line(183, -1, 1, "They expect to attack");
    c.events.back().nation = 2;
    line(184, 0, 1, "Army: a weak spot in the enemy line");
    line(185, 0, 0, "Army: a weak spot in the enemy line");
    line(186, 0, 1, "Town lost");
    c.events.back().what = Event::TownFalls, c.events.back().nation = 2, c.events.back().other = 1, c.events.back().secret = false;
    line(187, 0, 1, "Town recovered");
    c.events.back().what = Event::TownFalls, c.events.back().other = 2;
    const ui::field::Dispatch d(c, 1);
    CHECK(d.warnings == 1 && d.watch.size() == 2);
    CHECK(d.watch[0].reports == 2 && d.watch[0].latest->hour == 181);
    CHECK(d.watch[1].kind == ui::Matter::ThinPlace && d.watch[1].latest->cell == 1);
    CHECK(d.gained == 1 && d.lost == 0 && d.headlines.size() == 1);
    c.owner[1] = 1;
    CHECK(ui::field::Dispatch(c, 1).watch.size() == 1);
    c.hour += 7 * 24;
    CHECK(ui::field::Dispatch(c, 1).watch.empty() && ui::field::Dispatch(c, 1).headlines.empty());
    return 0;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--france") return transfers();
    CHECK(reports() == 0);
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
