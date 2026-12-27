#include "map/weather.hpp"
#include "calendar.hpp"
#include "map/codec.hpp"
#include "map/land.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>

namespace map {
bool Weather::open(const std::string& path, std::string& error) {
    std::ifstream f(path, std::ios::binary);
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    table_ = std::make_shared<Table>();
    Table& t = *table_;
    if (b.empty() && (t.file = openSource(path + ".parts"))) {
        std::vector<uint8_t> room;
        uint32_t h[6];                                  // two words of magic, the side, the days, the first of them, days to a part
        const uint8_t* p = t.file->read(0, sizeof h, room);
        if (p) std::memcpy(h, p, sizeof h);
        if (!p || std::memcmp(h, "WW2SKYP", 8) || h[2] != uint32_t(kSide) || h[4] < 19360101 || h[4] > 19390101 || h[4] % 10000 != 101 || h[3] < 2500 || h[3] > 100000 || h[5] != kPart) { table_.reset(), error = path + ".parts is not a weather file of this version"; return false; }
        t.parts.resize((h[3] + kPart - 1) / kPart);
        if (!(p = t.file->read(sizeof h, t.parts.size() * sizeof(Part), room))) { table_.reset(), error = path + ".parts is cut short"; return false; }
        std::memcpy(t.parts.data(), p, t.parts.size() * sizeof(Part));
        t.data.resize(size_t(h[3]) * kSide * kSide * kFields), t.here = std::make_unique<std::atomic<bool>[]>(t.parts.size());
        t.days = int(h[3]), t.first = -calendar::dayOf(int(h[4] / 10000), 1, 1);
        return true;
    }
    if (b.size() < 24 || std::memcmp(b.data(), "WW2SKY1", 8)) { table_.reset(), error = "cannot read " + path; return false; }
    uint32_t h[4];
    std::memcpy(h, b.data() + 8, 16);
    t.data.resize(size_t(h[1]) * kSide * kSide * kFields);
    if (h[0] != uint32_t(kSide) || h[2] < 19360101 || h[2] > 19390101 || h[2] % 10000 != 101 || h[1] < 2500 || ZSTD_decompress(t.data.data(), t.data.size(), b.data() + 24, h[3]) != t.data.size()) { table_.reset(), error = path + " is not a weather file of this version"; return false; }
    t.days = int(h[1]), t.first = -calendar::dayOf(int(h[2] / 10000), 1, 1);          // Europe's table begins with 1939, Asia's with 1937
    return true;
}
}
