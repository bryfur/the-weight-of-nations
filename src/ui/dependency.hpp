#pragma once

namespace ui {
// A plan can depend on another friendly battalion. A small field may have none.
template<class Eligible>
int nextDependency(int count, int self, int current, int step, Eligible eligible) {
    if (current < 0 || current >= count) current = self;
    for (int i = 0; i < count; ++i) {
        current = (current + step + count) % count;
        if (current != self && eligible(current)) return current;
    }
    return -1;
}
}
