#pragma once
#include "operations.hpp"

namespace ui::debrief {
using Member = Operations::Member;
using Plan = Operations::Plan;

inline std::string duration(int hours) {
    if (hours < 24) return std::to_string(hours) + " h";
    return std::to_string(hours / 24) + " d" + (hours % 24 ? " " + std::to_string(hours % 24) + " h" : "");
}

inline std::string outcome(const Plan& op) {
    const int secured = op.count(Member::Reached);
    if (op.live()) return op.count(Member::Blocked) ? "Needs attention" : "In progress";
    if (!secured) return "Orders ended";
    return size_t(secured) == op.members.size() ? "Objectives secured" : "Partial success";
}

inline std::string summary(const Plan& op) {
    const int end = op.finished();
    return std::to_string(op.count(Member::Reached)) + "/" + std::to_string(op.members.size()) +
           " secured, " + std::to_string(op.losses()) + " lost" + (end < 0 ? "" : " in " + duration(end - op.start));
}

inline std::string timing(const Member& a, int now) {
    if (a.expected < 0 || a.state == Member::Replaced) return "";
    if (a.live()) return now > a.expected ? duration(now - a.expected) + " overdue" : "Due in " + duration(a.expected - now);
    if (a.finished < 0) return "";
    const int delta = a.finished - a.expected;
    if (!delta) return "On time";
    return duration(std::abs(delta)) + (delta < 0 ? " early" : " late");
}

inline const char* obstacle(int reason) {
    using campaign::Hq;
    switch (reason) {
    case Hq::Paid: return "Loss limit reached";
    case Hq::Dry: return "Supplies ran short";
    case Hq::Held: return "Advance stalled";
    case Hq::Alone: return "Isolated advance";
    case Hq::CutOff: return "Supply line cut";
    case Hq::Nobody: return "No enemy left";
    default: return "";
    }
}

inline const char* advice(int reason) {
    using campaign::Hq;
    switch (reason) {
    case Hq::Paid: return "Rest or commit reserves before pressing on.";
    case Hq::Dry: return "Wait for resupply before resuming.";
    case Hq::Held: return "Reinforce the attack or change the axis.";
    case Hq::Alone: return "Wait for the flanking armies.";
    case Hq::CutOff: return "Reopen the supply route first.";
    default: return "Review orders before resuming.";
    }
}
} // namespace ui::debrief
