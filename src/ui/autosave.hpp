#pragma once
#include <string>

namespace ui {
struct Autosave {
    int last = -1;
    std::string warning;

    template<class Write>
    bool attempt(int hour, bool accelerated, Write write) {
        if (accelerated && warning.empty() && last >= 0 && hour >= last && hour - last < 7 * 24) return true;
        std::string error;
        if (!write(error)) {
            warning = "Not saved: " + error;
            return false;
        }
        last = hour;
        warning.clear();
        return true;
    }
};
}
