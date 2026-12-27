// Historical defaults when a unit lacks an explicit type.
#include "sim/sim.hpp"
namespace sim {
int fallbackType(Usual what) { return typeByName(what == Usual::Gun ? "105 mm battery" : "German rifle company"); }
}
