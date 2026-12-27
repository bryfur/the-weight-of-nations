// Access to ports and straits in this setting.
#include "navy/navy.hpp"
namespace navy {
bool Navy::friendly(const Shore& s, uint8_t nation, int port) const {
    const Port& p = book->ports[size_t(port)];
    if (p.station) return p.name == "Atlantic Ocean" || (p.power && s.lets(nation, p.power));
    return s.lets(nation, holder(s, p));
}
uint64_t Navy::shut(const Shore& s, uint8_t nation) const {
    uint64_t out = 0;
    for (size_t i = 0; i < book->water.passages.size() && i < 64; ++i) {
        const Passage& p = book->water.passages[i];
        for (auto& o : p.owners) for (int n = 1; n < here_; ++n) if (book->nations[size_t(n)] == o) {
            const bool gate = s.enemies(uint8_t(n), nation) || (o == "Germany" && nation != n && !s.allied(uint8_t(n), nation) && s.war(uint8_t(n)));
            const bool turks = o == "Turkey" && n != nation && s.war(nation) && !s.allied(uint8_t(n), nation);
            if ((gate || turks) && !s.fallen[size_t(n)]) out |= 1ull << i;
        }
    }
    return out;
}
}
