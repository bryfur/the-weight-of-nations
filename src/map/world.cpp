#include "map/world_io.hpp"
#include "map/ball.hpp"
#include "map/parts.hpp"
#include "calendar.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <tuple>
#include <utility>

namespace map {
namespace ball {
constexpr double kStretch = 1.0004253945259203;
constexpr Dir kMid{0.5801407714710233, 0.2111539724996837, 0.7866706332224489};                                      // the chart's middle, 52 N 20 E
constexpr Dir kEast{-0.3420201433256687, 0.9396926207859084, 0}, kNorth{-0.7392285890281132, -0.2690572027248365, 0.6173729139064907};

const Plane kPlanes[kCharts] = {{kMid, kEast, kNorth, kStretch, 0},
    {{-0.34754674901367766, 0.8602083894313265, 0.373165893406655}, {-0.9271838545667874, -0.37460659341591207, 0}, {0.1397904041080724, -0.3459933914416413, 0.9277646339444142},     // 22 N 112 E
     1.0009626789011403, 640000}};
// Where Europe's chart lies on the ball, degrees: the map as it was first made, and the land south of it once that is there (World::openSouth). shaders/globe.glsl,
// chartShare(), has the same.

constexpr double kSouth = 20, kSouthWest = -17;
bool charted(double lon, double lat) { return primary(lon, lat) || (southern && lon > kSouthWest && lon < 60 && lat > kSouth && lat < 72); }
// Asia's chart is its square, as far as it lies east of Europe's: map::whose(). How far inside a place is, metres; from kFade on nothing of the globe shows through.
const Coverage coverage{-25, 60, 34, 72, kSouthWest, kSouth, 220000};
double within(double x, double y, double lon, double lat) {
    x -= map::east(1);
    const double t = std::clamp((lat - 33) / 2, 0.0, 1.0), west = 60 + 2 * t * t * (3 - 2 * t);
    return std::min({x + 4096000, 4096000 - x, y + 3686400, 4505600 - y, (lon < -120 ? 1e9 : lon - west) * 111195 * std::cos(lat * kDeg)});
}
// Far enough inside that nothing of the globe shows through.
bool inner(double lon, double lat) {
    return lon < 56.7 && lat < 69.95 && ((lon > -21.7 && lat > 36.05) || (southern && lon > kSouthWest + 3.3 && lat > kSouth + 2.05));
}

}  // namespace ball

const Chart charts[kCharts] = {{"europe", 52, 20, 0}, {"asia", 22, 112, 640000}};           // tools/map/chart.py has the same
int whose(double lon, double lat) { return chart() ? chart() : openCharts() > 1 && lon >= (lat > 34 ? 62 : 60) ? 1 : 0; }
bool World::open(const std::string& terrain, const std::string& vectors, std::string& error) {
    left = kX0 + east(chart);
    file_ = openSource(terrain);
    std::vector<uint8_t> room;
    const uint8_t* p = file_ ? file_->read(0, sizeof(Header), room) : nullptr;
    sum_ = 0;
    if (!p) { error = "cannot read " + terrain; return false; }
    Header h;
    std::memcpy(&h, p, sizeof h);
    entries_ = std::memcmp(h.magic, "WW2MAP1", 8) ? nullptr : table<Entry>(*file_, h.index, h.count, index_);
    if (!entries_) { error = terrain + " is not a terrain file"; return false; }
    leaf_ = int(h.leaf), count_ = h.count;
    add(entries_, count_ * sizeof(Entry));
    terrain_ = sum_;
    if (chart) return openChart(vectors, error);
    if (const size_t cut = terrain.rfind('/'); (southFile_ = openSource(terrain.substr(0, cut == std::string::npos ? 0 : cut + 1) + "south.map"))) {
        const uint8_t* q = southFile_->read(0, sizeof(Header), room);
        if (q) std::memcpy(&h, q, sizeof h);
        south_ = !q || std::memcmp(h.magic, "WW2MAP1", 8) || int(h.leaf) + 1 != leaf_ ? nullptr : table<Entry>(*southFile_, h.index, h.count, southIndex_);
        if (south_) southCount_ = h.count, add(south_, southCount_ * sizeof(Entry)), terrain_ = sum_, ball::southern = true;
        else fprintf(stderr, "south.map is no terrain file of this version: the land ends with Europe\n"), southFile_.reset();
    }
    // europe.same (out/squares --as): this terrain counts as another for whoever fights on it. Heights and water have been put right to look at, and the squares of the wars that
    // are being fought are to stay as they were. It names the sum of the one and of the other, with south.map in it, and is of no use beside any third.
    if (const auto b = readWhole(terrain.substr(0, terrain.rfind('/') + 1) + "europe.same"); !b.empty()) {
        unsigned long long own = 0, as = 0;
        if (std::sscanf(std::string(b.begin(), b.end()).c_str(), "WW2SAME1 %llx %llx", &own, &as) == 2 && own == sum_) sum_ = as, terrain_ = sum_, lent = true, fprintf(stderr, "europe.same: the war goes by the squares of the map before this one\n");
        else fprintf(stderr, "europe.same is not of this europe.map and south.map: not used\n");
    }
    if (!readVectors(vectors, error)) return false;
    auto slash = vectors.rfind('/');
    const std::string dir = slash == std::string::npos ? "" : vectors.substr(0, slash + 1);
    folder = dir;
    openStreets(streetsFrom), openNet(dir + "europe.net"), openLand(dir + "europe.land"), openForts(std::ifstream("data/map/forts.tsv") ? "data/map/forts.tsv" : dir + "forts.tsv"), openWorks("data/nation/works.tsv"), openBases("data/map/bases.tsv"), openShores("data/map/shores_1939.tsv"), openHarbours("data/map/harbours.tsv"), openHarbours("data/map/harbours_channel.tsv"), openHarbours("data/map/harbours_west.tsv"), openHarbours("data/map/ouvrages.tsv"), openDepth(dir + "europe.depth"), openAreas(dir + "europe.areas", "data/map/areas.tsv"), openEarlier(dir + "names-1936.tsv"), openBorderTowns("data/map/border_towns.tsv"), openRegions("data/map/regions.tsv"), openCores("data/map/cores.tsv"), openCityHouses("data/map/city_houses.tsv"), openLandmarks("data/map/landmarks.tsv"), openSouth(dir), openTunnels(dir + "rail-tunnels.lin"), openPlans("data/map/town_plans.tsv");
    return true;
}

namespace { std::vector<std::unordered_map<std::string, std::string>> rowsOf(const std::string& path); }
// A further chart: asia.map, and beside it asia.areas (whose land each kilometre is, by the rows of world.globe's table, so that data/world/owners.tsv, cuts.tsv and occupied.tsv
// say it for the globe and the chart at once) and asia.vec (towns and dated lines). Both are made by tools/map/chart_vectors.py, where their forms stand. Without them there is
// bare land. What Europe's chart has in tables of its own (forts, works, harbours) is not read.
bool World::openChart(const std::string& vectors, std::string& error) {
    mixed_ = true;
    const auto slash = vectors.rfind('/');
    const std::string dir = slash == std::string::npos ? "" : vectors.substr(0, slash + 1), name = dir + charts[chart].name;
    folder = dir;
    for (auto& d : detail_) d.squares.resize(size_t(1) << (2 * d.level));
    ownerSide = 8192, owner.assign(size_t(ownerSide) * ownerSide, 0);
    const auto shift = int32_t(east(chart) * 10);                       // its files count from its own middle
    const auto points = [&](Reader& r, uint32_t k, std::vector<int32_t>& to) {
        to.resize(size_t(k) * 2), std::memcpy(to.data(), r.p, size_t(k) * 8), r.p += size_t(k) * 8;
        for (size_t i = 0; i < to.size(); i += 2) to[i] += shift;
    };
    if (!globe) globe = std::make_shared<Globe>(), globe->open(dir + "world.globe") ? void() : globe.reset();
    const auto dated = [&](int day) { if (day != INT32_MIN && day != INT32_MAX) (day <= linesOf ? since = std::max(since, day) : until = std::min(until, day)); };      // something is otherwise from that day on
    since = INT32_MIN, until = INT32_MAX;
    if (era < 0) era = linesOf >= 1339, dated(1339);                    // which of the two days whose owners are known
    std::vector<uint16_t> area;
    if (const std::vector<uint8_t> b = readFar(name + ".areas"); b.size() > 24 && !std::memcmp(b.data(), "WW2AREA2", 8)) {
        Reader r{b.data() + 8, b.data() + b.size()};
        const auto sum = r.get<uint64_t>();
        const auto side = r.get<uint32_t>(), z = r.get<uint32_t>();
        if (!globe || sum != globe->areaSum) return error = name + ".areas was made for another world.globe: tools/map/chart_vectors.py --areas", false;
        area.resize(size_t(side) * side);
        if (side != ownerSide || !r.require(z) || ZSTD_decompress(area.data(), area.size() * 2, r.p, z) != area.size() * 2) return error = name + ".areas is damaged", false;
        r.p += z;
        for (size_t y = 0; y < side; ++y) for (size_t x = 1; x < side; ++x) area[y * side + x] = uint16_t(area[y * side + x] + area[y * side + x - 1]);
        // The countries of this chart: the owners and holders of its areas, numbered from 1 in the order of data/world/countries.tsv.
        std::vector<double> sx(globe->realms.size()), sy(sx), n(sx);
        std::vector<uint8_t> also(globe->realms.size(), 0);
        rows_.assign(1, 0);
        for (size_t i = 0; i < area.size(); ++i) {
            const uint16_t a = area[i] < globe->areas.size() ? area[i] : uint16_t(0);
            if (i % side == 0 || a != runs_.back().area) { if (i && i % side == 0) rows_.push_back(uint32_t(runs_.size())); runs_.push_back({uint16_t(i % side), a}); }
            if (!a) continue;
            const uint16_t o = globe->areas[a].owner[era];
            sx[o] += double(i % side), sy[o] += double(i / side), ++n[o], also[globe->areas[a].holder[era]] = 1;
        }
        rows_.push_back(uint32_t(runs_.size()));
        number_.assign(globe->realms.size(), 0);
        for (size_t o = 1; o < number_.size(); ++o) if ((n[o] > 0 || also[o]) && countries.size() < 254) {
            const Realm& q = globe->realms[o];
            const double m = std::max(n[o], 1.0);
            number_[o] = uint8_t(countries.size() + 1);
            countries.push_back({number_[o], uint8_t(q.colour), uint8_t(q.colour >> 8), uint8_t(q.colour >> 16), float(left + (sx[o] / m + 0.5) * 1000), float(kY0 + (sy[o] / m + 0.5) * 1000), float(std::sqrt(n[o]) * 420), q.name[era]});
        }
        take({}), ownerChanges_ = 0;
        std::vector<int32_t> pts;
        for (uint32_t m = r.get<uint32_t>(); m-- && r.ok();) {
            auto one = r.get<uint16_t>(), other = r.get<uint16_t>();
            const auto k = r.get<uint32_t>();
            if (!r.require(k, 8)) return error = name + " has incomplete points", false;
            points(r, k, pts);
            if (!one) std::swap(one, other);
            if (one && one < globe->areas.size() && other < globe->areas.size()) addLine(Border, 0, pts, one, other);
        }
        add(b.data(), b.size());
    }
    // The second and the third hold railways whose terms ask for sharing alike.
    for (const std::string& path : {vectors, name + "-odbl.vec", name + "-bysa.vec"}) if (const std::vector<uint8_t> b = readFar(path); b.size() >= 16 && !std::memcmp(b.data(), "WW2VEC2", 8)) {
        Reader r{b.data() + 8, b.data() + b.size()};
        for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
            Place p;
            p.x = float(r.get<float>() + east(chart)), p.y = r.get<float>(), p.people = r.get<uint32_t>(), p.rank = r.get<uint8_t>(), p.capital = r.get<uint8_t>() & 1;
            const auto a = r.get<uint16_t>();
            p.name = r.str(), p.now = r.str(), p.row = uint32_t(places.size());
            if (globe && a < globe->areas.size()) for (auto& c : countries) if (c.name == globe->realms[globe->areas[a].owner[era]].name[era]) p.owner = c.id;
            places.push_back(std::move(p));
        }
        std::vector<int32_t> pts;
        for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
            const auto kind = r.get<uint8_t>(), rank = r.get<uint8_t>();
            r.get<uint16_t>();                                          // millimetres of a railway's gauge, metres of a river: nobody asks yet
            const auto from = r.get<int32_t>(), to = r.get<int32_t>();
            const std::string line = r.str();
            const auto k = r.get<uint32_t>();
            if (!r.require(k, 8)) return error = name + " has incomplete points", false;
            points(r, k, pts);
            const bool runs = linesOf >= from && linesOf < to;
            dated(from), dated(to);
            if (kind == River && !runs && from == INT32_MIN) {                          // a bed that is dry on this day: the cover knows the water of today only
                Course c;
                for (size_t i = 0; i + 1 < pts.size(); i += 2) {
                    const double x = pts[i] / 10.0, y = pts[i + 1] / 10.0;
                    c.xy.push_back(x), c.xy.push_back(y), c.x0 = std::min(c.x0, x), c.x1 = std::max(c.x1, x), c.y0 = std::min(c.y0, y), c.y1 = std::max(c.y1, y);
                }
                dryBeds_.push_back(std::move(c));
            }
            if (!runs) continue;
            if (kind == Rail) {
                Line l;
                l.kind = Rail, l.width = rank ? 1.0f : 1.4f, l.flags = rank ? kNarrow : 0, l.id = uint32_t(rails_.size());
                for (int32_t v : pts) l.xy.push_back(v / 10.0);
                rails_.push_back(std::move(l));
            }
            addLine(kind, rank, pts, 0, 0);
        }
        if (!r.ok()) return error = path + " is cut short", false;
        add(b.data(), b.size());
    }
    std::stable_sort(places.begin(), places.end(), [](const Place& a, const Place& b) { const int ra = a.capital ? -1 : a.rank, rb = b.capital ? -1 : b.rank; return ra != rb ? ra < rb : a.people > b.people; });
    if (const std::vector<uint8_t> b = readFar(name + "-gaps.lin"); b.size() > 12 && !std::memcmp(b.data(), "WW2LIN1", 8)) {        // links that the dated railways lack, by today's rails (ODbL)
        Reader r{b.data() + 8, b.data() + b.size()};
        readLines(r, shift), add(b.data(), b.size());
    }
    if (const std::vector<uint8_t> b = readFar(name + ".wet"); b.size() > 12 && !std::memcmp(b.data(), "WW2WET1", 8)) {
        Reader r{b.data() + 8, b.data() + b.size()};
        for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
            Flood f;
            const auto from = r.get<int32_t>(), to = r.get<int32_t>();
            f.x0 = r.get<double>() + east(chart), f.y0 = r.get<double>(), f.cell = r.get<double>(), f.w = int(r.get<uint32_t>()), f.h = int(r.get<uint32_t>());
            const auto z = r.get<uint32_t>();
            if (!r.require(z) || f.w < 2 || f.h < 2 || f.w > 20000 || f.h > 20000) break;
            f.wet.resize(size_t(f.w) * size_t(f.h));
            const bool good = ZSTD_decompress(f.wet.data(), f.wet.size(), r.p, z) == f.wet.size();
            r.p += z, dated(from), dated(to);
            if (!good || linesOf < from || linesOf >= to) continue;
            for (int y = 0; y < f.h; ++y) for (int x = 1; x < f.w; ++x) f.wet[size_t(y) * size_t(f.w) + size_t(x)] = uint8_t(f.wet[size_t(y) * size_t(f.w) + size_t(x)] + f.wet[size_t(y) * size_t(f.w) + size_t(x) - 1]);
            const calendar::Date now = calendar::dateOf(linesOf);
            const int month = now.month;
            for (int k = -1; k < 2; ++k) for (int m : {5, 6, 11, 12}) dated(calendar::dayOf(now.year + k, m, 1));
            f.season = month >= 6 && month <= 10 ? 0 : month == 5 || month == 11 ? -8 : -14;                 // its water came with the rains of the summer
            floods_.push_back(std::move(f));
        }
        add(b.data(), b.size());
    }
    openNet(name + ".net"), openTunnels(name + "-tunnels.lin");
    day_ = linesOf, quarter_ = quarter(linesOf);                        // the roads made in the war are there from their quarter on
    openLand(name + ".land"), openDepth(name + ".depth"), openRegions("data/map/regions_asia.tsv"), openBases("data/world/airfields.tsv");
    std::erase_if(bases, [&](const Base& b) {                           // laid out in the war itself
        const size_t i = b.note.rfind("rom 19");
        const int from = i == std::string::npos ? INT32_MIN : calendar::dayOf(std::atoi(b.note.c_str() + i + 4), 1, 1);
        return dated(from), from > linesOf;
    });
    for (auto& r : rowsOf("data/world/ports.tsv")) {
        Base b;
        b.port = true, b.name = r["base"], b.size = std::clamp(std::atoi(r["size"].c_str()), 1, 5);
        if (const uint16_t q = globe ? globe->realm(r["land"]) : uint16_t(0)) b.nation = globe->realms[q].name[era];
        project(chart, std::strtod(r["lon"].c_str(), nullptr), std::strtod(r["lat"].c_str(), nullptr), b.x, b.y), bases.push_back(std::move(b));
    }
    std::erase_if(bases, [&](const Base& b) { return b.x < left || b.y < kY0 || b.x > left + kRoot || b.y > kY0 + kRoot; });
    return true;
}

namespace {
std::vector<std::string> columns(const std::string& line) {
    std::vector<std::string> c(1);
    for (char k : line) if (k == '\t') c.emplace_back(); else c.back() += k;
    return c;
}
}  // namespace

void World::openWorks(const std::string& path) {
    static const char* kinds[] = {"mines", "oremines", "steelworks", "synthetic", "refinery", "buna", "smelters", "powder", "floor"};
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        const auto k = c.size() < 9 ? std::end(kinds) : std::find(std::begin(kinds), std::end(kinds), c[2]);
        if (l[0] == '#' || k == std::end(kinds)) continue;
        Work w;
        w.id = c[0], w.name = c[1], w.kind = Work::Kind(k - kinds), w.makes = c[3], w.region = c[4], w.nation = c[5], w.share = std::atoi(c[8].c_str());
        project(chart, std::strtod(c[6].c_str(), nullptr), std::strtod(c[7].c_str(), nullptr), w.x, w.y);
        if (c.size() > 12) calendar::span(c[12], w.from, w.to);
        if (!w.share) w.output = 0;                             // not built yet, or worked out
        works.push_back(std::move(w));
    }
}

void World::openBases(const std::string& path) {
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        if (l[0] == '#' || c.size() < 7 || (c[0] != "airfield" && c[0] != "port")) continue;
        Base b;
        b.port = c[0] == "port", b.name = c[1], b.nation = c[2], b.size = std::clamp(std::atoi(c[5].c_str()), 1, 5), b.note = c[6];
        project(chart, std::strtod(c[3].c_str(), nullptr), std::strtod(c[4].c_str(), nullptr), b.x, b.y);
        bases.push_back(std::move(b));
    }
}

void World::openRegions(const std::string& path) {
    std::ifstream f(path);
    auto list = [](const std::string& s) { std::vector<std::string> v(1); for (char k : s) if (k == ',') v.emplace_back(); else v.back() += k; return v; };
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        if (l[0] == '#' || c.size() < 8 || c[0] == "name") continue;
        Region r;
        r.name = c[0], r.stems = list(c[1]);
        if (c[2] != "*") for (auto& n : list(c[2])) for (auto& k : countries) if (k.name == n) r.countries.push_back(k.id);
        r.west = std::strtod(c[3].c_str(), nullptr), r.south = std::strtod(c[4].c_str(), nullptr), r.east = std::strtod(c[5].c_str(), nullptr), r.north = std::strtod(c[6].c_str(), nullptr), r.above = std::strtof(c[7].c_str(), nullptr);
        if (c[2] == "*" || !r.countries.empty()) regions.push_back(std::move(r));
    }
}

void World::openBorderTowns(const std::string& path) {
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        if (l.empty() || l[0] == '#' || c.size() < 5 || c[0] == "on_map") continue;
        double x, y;
        project(chart, std::strtod(c[1].c_str(), nullptr), std::strtod(c[2].c_str(), nullptr), x, y);
        for (auto& p : places) if (p.name == c[0] && std::hypot(double(p.x) - x, double(p.y) - y) < 5000) for (auto& k : countries) if (k.name == c[4]) p.owner = k.id, p.name = c[3];
    }
}

bool World::famous(double x, double y, double margin) const {
    for (auto* all : {&landmarks, &grounds}) for (auto& b : *all) if (const double dx = x - b.x, dy = y - b.y; !b.bridge && std::fabs(dx) < 1000 && std::fabs(dy) < 1000) {
        const double c = std::cos(b.turn), s = std::sin(b.turn);
        if (std::fabs(dx * c + dy * s) < b.length / 2 + margin && std::fabs(dy * c - dx * s) < b.depth / 2 + margin) return true;
    }
    return false;
}

void World::openLandmarks(const std::string& path) {
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        if (l[0] == '#' || c.size() < 11 || (c[0] != "building" && c[0] != "bridge" && c[0] != "ground") || landmarks.size() >= 65536) continue;
        auto num = [&](size_t i) { return std::strtof(c[i].c_str(), nullptr); };
        Landmark o;
        o.bridge = c[0] == "bridge", o.name = c[1], o.model = c[2];
        project(chart, std::strtod(c[3].c_str(), nullptr), std::strtod(c[4].c_str(), nullptr), o.x, o.y);
        o.turn = num(5) * 3.14159265f / 180, o.clear = num(6), o.length = num(7), o.depth = num(8), o.height = num(9), o.spans = std::atoi(c[10].c_str());
        if (int a, b; c[0] == "building" && std::sscanf(c[10].c_str(), "%d..%d", &a, &b) == 2) o.spans = 0, o.from = a, o.to = b;
        (c[0] == "ground" ? grounds : landmarks).push_back(std::move(o));
    }
}

void World::openAreas(const std::string& path, const std::string& table) {
    std::ifstream f(path, std::ios::binary), t(table);
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    if (b.size() < 20 || std::memcmp(b.data(), "WW2AREA1", 8) || !t) return;
    Reader r{b.data() + 8, b.data() + b.size()};
    const auto side = r.get<uint32_t>(), z = r.get<uint32_t>();
    if (side != ownerSide || !r.require(z)) { fprintf(stderr, "%s does not fit the borders\n", path.c_str()); return; }
    std::vector<uint8_t> grid(size_t(side) * side);
    if (ZSTD_decompress(grid.data(), grid.size(), r.p, z) != grid.size()) { fprintf(stderr, "%s is damaged\n", path.c_str()); return; }
    r.p += z;
    // States that were gone by 1939 are countries too, with ids of their own.
    auto number = [&](const std::string& name) {
        uint8_t most = 0;
        for (auto& c : countries) { if (c.name == name) return c.id; most = std::max(most, c.id); }
        Country c{uint8_t(most + 1), 134, 122, 150, 0, 0, 0, name};
        if (name == "Austria") c.r = 176, c.g = 96, c.b = 84; else if (name == "Czechoslovakia") c.r = 112, c.g = 132, c.b = 168;
        countries.push_back(c);
        return c.id;
    };
    areas.assign(1, {});
    for (std::string l; std::getline(t, l);) {
        const auto c = columns(l);
        if (l.empty() || l[0] == '#' || c.size() < 3) continue;
        if (c[0] == "area") {
            for (size_t i = 2; i < c.size(); ++i) { int y = 0, m = 0, d = 0; std::sscanf(c[i].c_str(), "%d-%d-%d", &y, &m, &d); areaDays.push_back(calendar::dayOf(y, m, d)); }
            continue;
        }
        Area a{c[1], {}};
        for (size_t i = 2; i < c.size(); ++i) a.owners.push_back(number(c[i]));
        if (a.owners.size() != areaDays.size() || std::atoi(c[0].c_str()) != int(areas.size())) { fprintf(stderr, "%s: bad row %s\n", table.c_str(), c[0].c_str()); areas.clear(); return; }
        areas.push_back(std::move(a));
    }
    for (uint8_t& v : grid) if (v != 255 && v >= areas.size()) { fprintf(stderr, "%s and %s do not belong together\n", path.c_str(), table.c_str()); areas.clear(); return; }
    area_ = std::move(grid);
    for (auto& d : detail_) for (auto& q : d.squares) std::erase_if(q, [](const Segment& s) { return s.kind == Border; });      // the ones here know what they part
    std::vector<int32_t> pts;
    for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
        const auto one = r.get<uint8_t>(), other = r.get<uint8_t>();
        const auto m = r.get<uint32_t>();
        if (!r.require(m, 8) || one >= areas.size() || other >= areas.size()) break;
        pts.resize(size_t(m) * 2);
        std::memcpy(pts.data(), r.p, size_t(m) * 8), r.p += size_t(m) * 8;
        addLine(Border, 0, pts, one, other);
    }
    // Where the names of those states stand: the widest place is good enough by the middle.
    for (auto& c : countries) if (c.reach <= 0) {
        double sx = 0, sy = 0, n = 0;
        for (size_t i = 0; i < area_.size(); i += 7) if (const uint8_t a = area_[i]; a && a != 255 && areas[a].owners[0] == c.id) sx += double(i % side), sy += double(i / side), ++n;
        if (n > 0) c.x = float(left + (sx / n + 0.5) * 1000), c.y = float(kY0 + (sy / n + 0.5) * 1000), c.reach = float(std::sqrt(n * 7) * 300);
    }
    setOwners(ownersOn(calendar::dayOf(1939, 9, 1)));                // the day europe.vec describes
    ownerChanges_ = 0;
}

void World::openEarlier(const std::string& path) {
    std::ifstream f(path);
    std::vector<uint32_t> at(places.size());                    // they were sorted since
    for (uint32_t i = 0; i < places.size(); ++i) at[places[i].row] = i;
    for (std::string l; std::getline(f, l);) {
        const auto c = columns(l);
        if (l.empty() || l[0] == '#' || c.size() < 3) continue;
        const auto row = size_t(std::atoi(c[0].c_str())), i = row < at.size() ? size_t(at[row]) : places.size();
        if (i >= places.size() || places[i].name != c[1]) { fprintf(stderr, "%s belongs to other vectors\n", path.c_str()); earlier_.clear(); return; }
        if (const uint8_t a = areaAt(double(places[i].x), double(places[i].y)); a && a < areas.size()) earlier_.push_back({uint32_t(i), a, c[2], c[1]});
    }
}

namespace {
// A table with a head line; the rows as they are in the file.
std::vector<std::unordered_map<std::string, std::string>> rowsOf(const std::string& path) {
    std::ifstream f(path);
    std::vector<std::unordered_map<std::string, std::string>> out;
    std::vector<std::string> head;
    for (std::string l; std::getline(f, l);) {
        if (l.empty() || l[0] == '#') continue;
        auto c = columns(l);
        if (head.empty()) { head = c; continue; }
        out.emplace_back();
        for (size_t i = 0; i < head.size() && i < c.size(); ++i) out.back()[head[i]] = c[i];
    }
    return out;
}
std::vector<int32_t> pointsOf(const std::string& s) {               // "lon lat;lon lat", to decimetres of the chart
    std::vector<int32_t> out;
    const char* p = s.c_str();
    for (double lon, lat, x, y; *p;) {
        char* e;
        lon = std::strtod(p, &e);
        if (e == p) break;
        lat = std::strtod(e, &e), project(0, lon, lat, x, y), out.push_back(int32_t(std::lround(x * 10))), out.push_back(int32_t(std::lround(y * 10)));
        for (p = e; *p == ';' || *p == ' ';) ++p;
    }
    return out;
}
bool southOf(double lon, double lat) { return ball::charted(lon, lat) && !ball::primary(lon, lat); }

// Lakes that were filled after 1939: data/world/newer_lakes.tsv. Read once, before the first tile.
} // namespace
const std::vector<Filled>& filled() {
    static const std::vector<Filled> all = [] {
        std::vector<Filled> out;
        for (auto& r : rowsOf("data/world/newer_lakes.tsv")) if (std::atoi(r["filled"].c_str()) > 1939) {
            Filled f{std::strtod(r["west"].c_str(), nullptr), std::strtod(r["south"].c_str(), nullptr), std::strtod(r["east"].c_str(), nullptr), std::strtod(r["north"].c_str(), nullptr)};
            for (int k = 0; k <= 8; ++k) for (int m = 0; m <= 8; ++m) {
                double x, y;
                project(0, f.w + (f.e - f.w) * k / 8, f.s + (f.n - f.s) * m / 8, x, y);
                f.x0 = std::min(f.x0, x), f.x1 = std::max(f.x1, x), f.y0 = std::min(f.y0, y), f.y1 = std::max(f.y1, y);
            }
            out.push_back(f);
        }
        return out;
    }();
    return all;
}

void World::southTowns() {
    if (!ball::southern) return;
    for (auto& r : rowsOf("data/world/towns.tsv")) {
        const double lon = std::strtod(r["lon"].c_str(), nullptr), lat = std::strtod(r["lat"].c_str(), nullptr);
        if (!southOf(lon, lat)) continue;
        double x, y;
        project(chart, lon, lat, x, y);
        Place p;
        p.x = float(x), p.y = float(y), p.name = r["name"], p.people = uint32_t(std::max(0, std::atoi(r["people_1939"].c_str()))), p.row = uint32_t(places.size());
        const std::string& what = r["what"];
        const int n = int(p.people), size = n >= 1000000 ? 1 : n >= 300000 ? 3 : n >= 100000 ? 4 : n >= 50000 ? 5 : n >= 20000 ? 6 : n >= 5000 ? 7 : 8;
        p.rank = uint8_t(what.find("port") != std::string::npos && size > 6 ? 6 : size);        // a harbour in the desert counts for more than its people
        const std::string& land = r["land"];
        p.capital = what.find("capital") != std::string::npos && (land == "EG" || land == "IQ" || land == "IR" || land == "SA");
        places.push_back(std::move(p));
    }
}

void World::openSouth(const std::string& dir) {
    globe = std::make_shared<Globe>();
    if (!globe->open(dir + "world.globe")) { globe.reset(), ball::southern = false; return; }
    if (!ball::southern || globe->south.empty() || ownerSide != 8192) { ball::southern = false; return; }
    // Whose: the land itself, if the chart has it as a country, else whoever holds it. One that has neither stays nobody's.
    std::vector<uint8_t> id(globe->realms.size(), 0);
    auto named = [&](const Realm& q) { for (auto& c : countries) if (c.name == q.name[1]) return c.id; return uint8_t(0); };
    for (size_t i = 1; i < id.size(); ++i) if (!(id[i] = named(globe->realms[i]))) id[i] = named(globe->realms[globe->realms[i].holder[1]]);
    std::vector<uint8_t> of(globe->areas.size(), 0);
    for (size_t a = 1; a < of.size(); ++a) of[a] = id[globe->areas[a].owner[1]];
    struct Sum { double x = 0, y = 0, n = 0; } sums[256];
    const size_t rows = globe->south.size() / ownerSide;
    for (size_t j = 0; j < rows; ++j) for (size_t i = 0; i < ownerSide; ++i) {
        const uint16_t a = globe->south[j * ownerSide + i];
        uint8_t& o = owner[j * ownerSide + i];
        if (a == 65535 || o != 255) continue;
        o = a < of.size() ? of[a] : uint8_t(0);
        auto& k = sums[o];
        k.x += double(i), k.y += double(j), ++k.n;
    }
    for (int k = 1; k < 255; ++k) if (sums[k].n > 0) southern_.push_back(uint8_t(k));
    // Names stand in the middle of the land, where it lies in the south and has no other.
    for (auto& c : countries) if (const auto& k = sums[c.id]; k.n > 0 && std::none_of(globe->realms.begin(), globe->realms.end(), [&](const Realm& q) { return q.name[1] == c.name && (q.id == "FR" || q.id == "IT" || q.id == "ES" || q.id == "GB" || q.id == "IR" || q.id == "TR"); }))
        c.x = float(left + (k.x / k.n + 0.5) * 1000), c.y = float(kY0 + (k.y / k.n + 0.5) * 1000), c.reach = float(std::sqrt(k.n) * 420);
    for (auto& l : globe->borders) {
        if (globe->areas[l.one].owner[1] == globe->areas[l.other].owner[1]) continue;
        std::vector<int32_t> pts;
        auto end = [&] { if (pts.size() > 2) addLine(Border, 0, pts, 0, 0); pts.clear(); };
        for (uint32_t i = 0; i < l.count; ++i) {
            const double lon = globe->points[2 * (l.first + i)] * 1e-6, lat = globe->points[2 * (l.first + i) + 1] * 1e-6;
            double x, y;
            project(chart, lon, lat, x, y);
            if (southOf(lon, lat)) pts.push_back(int32_t(x * 10)), pts.push_back(int32_t(y * 10));
            else end();
        }
        end();
    }
    for (auto& l : globe->rivers) if (l.one <= 5) {
        std::vector<int32_t> pts;
        auto end = [&] { if (pts.size() > 2) addLine(River, uint8_t(l.one), pts, 0, 0); pts.clear(); };
        for (uint32_t i = 0; i < l.count; ++i) {
            const double lon = globe->points[2 * (l.first + i)] * 1e-6, lat = globe->points[2 * (l.first + i) + 1] * 1e-6;
            double x, y;
            project(chart, lon, lat, x, y);
            if (southOf(lon, lat)) pts.push_back(int32_t(x * 10)), pts.push_back(int32_t(y * 10));
            else end();
        }
        end();
    }
    // What of a line lies in the south, to the kilometre: Europe's map has its own.
    auto within = [&](const std::vector<int32_t>& pts, auto&& add) {
        std::vector<int32_t> run;
        auto end = [&] { if (run.size() > 2) add(run); run.clear(); };
        for (size_t i = 0; i + 1 < pts.size(); i += 2) {
            const int steps = i ? std::max(1, int(std::hypot(double(pts[i]) - pts[i - 2], double(pts[i + 1]) - pts[i - 1]) / 1e4)) : 1;
            bool last = false;
            for (int k = i ? 1 : steps; k <= steps; ++k) {
                const double u = double(k) / steps, x = i ? pts[i - 2] + (double(pts[i]) - pts[i - 2]) * u : pts[i], y = i ? pts[i - 1] + (double(pts[i + 1]) - pts[i - 1]) * u : pts[i + 1];
                double lon, lat;
                unproject(x / 10, y / 10, lon, lat);
                const bool in = southOf(lon, lat);
                if (in && (run.empty() || k == steps)) run.push_back(int32_t(x)), run.push_back(int32_t(y));
                if (!in && !run.empty()) { run.push_back(int32_t(x)), run.push_back(int32_t(y)); end(); }
                last = in;
            }
            if (!last) end();
        }
        end();
    };
    for (auto& r : rowsOf("data/world/newer_lakes.tsv")) if (const std::string& way = r["river"]; way.size() > 2)      // the river through a lake that is not there yet
        within(pointsOf(way.substr(way.find(' ') + 1)), [&](const std::vector<int32_t>& pts) { addLine(River, uint8_t(std::atoi(way.c_str())), pts, 0, 0); });
    for (auto& r : rowsOf("data/world/rail.tsv")) {
        if (const int year = std::atoi(r["opened"].c_str()); year > 1939) continue;
        const bool narrow = std::atoi(r["gauge_mm"].c_str()) < 1300;
        within(pointsOf(r["points"]), [&](const std::vector<int32_t>& pts) {
            Line l;
            l.kind = Rail, l.width = narrow ? 1.0f : 1.4f, l.flags = narrow ? kNarrow : 0, l.id = uint32_t(rails_.size());
            for (int32_t v : pts) l.xy.push_back(v / 10.0);
            rails_.push_back(std::move(l)), addLine(Rail, narrow, pts, 0, 0);
        });
    }
    for (auto& r : rowsOf("data/world/roads.tsv")) {
        if (const int year = std::atoi(r["opened"].c_str()); year > 1939) continue;
        const std::string& s = r["surface"];
        const RoadClass c = s == "metalled" ? RoadClass::Main : s == "gravel" ? RoadClass::Secondary : RoadClass::Track;
        within(pointsOf(r["points"]), [&](const std::vector<int32_t>& pts) { addLine(Road, uint8_t(uint8_t(c) | uint8_t(s == "metalled" ? Surface::Asphalt : s == "gravel" ? Surface::Macadam : Surface::Dirt) << 3), pts, 0, 0); });
    }
    openBases("data/world/airfields.tsv");
    for (auto& r : rowsOf("data/world/ports.tsv")) {
        Base b;
        b.port = true, b.name = r["base"], b.size = std::clamp(std::atoi(r["size"].c_str()), 1, 5);
        if (const uint16_t q = globe->realm(r["land"])) b.nation = globe->realms[q].name[1];
        project(chart, std::strtod(r["lon"].c_str(), nullptr), std::strtod(r["lat"].c_str(), nullptr), b.x, b.y), bases.push_back(std::move(b));
    }
    std::erase_if(bases, [](const Base& b) { double lon, lat; unproject(b.x, b.y, lon, lat); return !ball::charted(lon, lat); });
    for (auto& p : places) if (!p.owner) if (const int x = int((p.x - left) / 1000), y = int((p.y - kY0) / 1000); x > 0 && y > 0 && x < 8191 && y < 8191)
        for (int d = 0; d < 9 && (!p.owner || p.owner == 255); ++d) p.owner = owner[size_t(y + d / 3 - 1) * ownerSide + size_t(x + d % 3 - 1)];
    ++ownerChanges_;
}

float World::share(int from, int to) const {
    return calendar::share(day_, from, to);
}

uint8_t World::quarter(int day) const {
    if (day == kShown) return quarter_;
    const calendar::Date d = calendar::dateOf(std::clamp(day, -3000, 5000));
    if (chart) return uint8_t(std::clamp((d.year - 1933) * 4 + (d.month - 1) / 3 + 1, 1, 254));
    const int last = (1939 - 1933) * 4 + 3, q = std::clamp((d.year - 1933) * 4 + (d.month - 1) / 3 + 1, 0, last);      // later ones are not on the map
    return q == last ? uint8_t(255) : uint8_t(q);
}

void World::openForts(const std::string& path) {
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        if (l.empty() || l[0] == '#' || l.starts_with("name\t")) continue;
        const auto c = columns(l);
        if (c.size() < 8) continue;
        Fort o;
        o.name = c[0], o.nation = c[1];
        o.kind = c[2] == "line" ? Fort::Line : c[2] == "area" ? Fort::Area : Fort::Work;
        o.width = std::strtof(c[3].c_str(), nullptr), o.strength = std::strtof(c[4].c_str(), nullptr), o.doubt = std::strtof(c[6].c_str(), nullptr);
        if (c.size() > 10) calendar::span(c[10], o.from, o.to);
        o.state = c[5] == "ready" ? Fort::Ready : c[5] == "partly" ? Fort::Partly : c[5] == "disarmed" ? Fort::Disarmed : Fort::Old;
        const char* p = c[7].c_str();
        for (;;) {
            char* e;
            double lon = std::strtod(p, &e), lat = std::strtod(e, &e), x, y;
            if (e == p) break;
            project(chart, lon, lat, x, y), o.xy.push_back(x), o.xy.push_back(y);
            p = *e == ';' ? e + 1 : e;
            if (!*p) break;
        }
        if (!o.xy.empty()) forts.push_back(std::move(o));
    }
}

bool World::readVectors(const std::string& path, std::string& error) {
    const std::vector<uint8_t> b = readWhole(path);
    if (b.size() < 12 || std::memcmp(b.data(), "WW2VEC1", 8)) { error = "cannot read " + path; return false; }
    Reader r{b.data() + 8, b.data() + b.size()};
    for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
        Country c;
        c.id = r.get<uint8_t>(), c.r = r.get<uint8_t>(), c.g = r.get<uint8_t>(), c.b = r.get<uint8_t>();
        c.x = r.get<float>(), c.y = r.get<float>(), c.reach = r.get<float>(), c.name = r.str();
        countries.push_back(std::move(c));
    }
    for (uint32_t n = r.get<uint32_t>(); n-- && r.ok();) {
        Place p;
        p.x = r.get<float>(), p.y = r.get<float>(), p.people = r.get<uint32_t>();
        p.rank = r.get<uint8_t>(), p.capital = r.get<uint8_t>(), p.owner = r.get<uint8_t>(), p.name = r.str();
        p.row = uint32_t(places.size());
        places.push_back(std::move(p));
    }
    southTowns();
    std::stable_sort(places.begin(), places.end(), [](const Place& a, const Place& b) {
        int ra = a.capital ? -1 : a.rank, rb = b.capital ? -1 : b.rank;
        return ra != rb ? ra < rb : a.people > b.people;
    });
    add(b.data(), b.size());
    for (auto& d : detail_) d.squares.resize(size_t(1) << (2 * d.level));
    readLines(r);
    // Railways whose licence asks for sharing alike are kept in files of their own.
    const auto slash = path.rfind('/');
    for (const char* name : {"rail-odbl.lin", "rail-bysa.lin", "rail-gaps.lin", "rail-africa.lin", "rail-missing.lin"}) {
        std::ifstream g((slash == std::string::npos ? "" : path.substr(0, slash + 1)) + name, std::ios::binary);
        std::vector<uint8_t> more((std::istreambuf_iterator<char>(g)), {});
        if (more.size() < 12 || std::memcmp(more.data(), "WW2LIN1", 8)) continue;
        add(more.data(), more.size());
        Reader q{more.data() + 8, more.data() + more.size()};
        readLines(q);
        if (!q.ok()) { error = std::string(name) + " is cut short"; return false; }
    }
    ownerSide = r.get<uint32_t>();
    auto z = r.get<uint32_t>();
    if (!r.require(z)) { error = path + " is cut short"; return false; }
    owner.resize(size_t(ownerSide) * ownerSide);
    if (ZSTD_decompress(owner.data(), owner.size(), r.p, z) != owner.size()) { error = path + ": bad ownership grid"; return false; }
    return true;
}

}
