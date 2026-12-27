#pragma once
#include "campaign/campaign.hpp"
#include <strategikon/operations.hpp>
#include <istream>
#include <ostream>

namespace ui {
struct Operations {
    using Member = strategikon::orders::Assignment;
    using Plan = strategikon::orders::Operation;
    std::vector<Plan> book;

    static std::string name(int serial) {
        static constexpr const char* names[] = {"Kestrel", "Beacon", "Pike", "Lantern", "Anvil", "Orchard", "Meridian", "Falcon"};
        return std::string(names[(serial - 1) % 8]) + " " + std::to_string(serial);
    }
    int next() const { return book.empty() ? 1 : book.back().serial + 1; }

    // Staff courses count all losses since approval. Direct attacks have a
    // separate account which starts when the order arrives at the front.
    static bool course(const campaign::Hq& q, int target) {
        return q.leave == campaign::Hq::ByCourse && q.chosen.objective == target;
    }
    void approve(const campaign::Campaign& c, int h) {
        using campaign::Hq;
        const auto& q = c.hqs[size_t(h)];
        campaign::Directive d;
        if (q.leave == Hq::ByCourse && (q.chosen.plan == Hq::Drive || q.chosen.plan == Hq::Strike ||
            q.chosen.plan == Hq::Trap || q.chosen.plan == Hq::Broad)) {
            d.stance = campaign::Stance::Attack;
            d.objective = q.chosen.objective;
        }
        sign(c, {{h, d}});
    }
    void sign(const campaign::Campaign& c, const std::vector<std::pair<int, campaign::Directive>>& orders) {
        Plan op{next(), c.hour, {}};
        auto add = [&](int h, const campaign::Directive& d) {
            const auto& q = c.hqs[size_t(h)];
            if (q.prepared && d.stance != campaign::Stance::Attack && d.against) return;
            // The previous account may already have been cleared by the signature.
            supersede(book, h, 0, c.hour);
            if (d.stance != campaign::Stance::Attack || d.objective < 0) return;
            const bool continuing = q.runs && q.running.stance == campaign::Stance::Attack &&
                                    q.running.objective == d.objective && !q.prepared;
            op.members.push_back({h, d.objective, continuing ? q.total : 0});
        };
        for (auto& [h, d] : orders) {
            if (c.hqs[size_t(h)].level <= 2) add(h, d);
            else for (size_t i = 0; i < c.hqs.size(); ++i) {
                const auto& child = c.hqs[i];
                if (child.parent != h || child.level > 2 || child.nation != c.hqs[size_t(h)].nation) continue;
                if ((child.prepared && child.plan_.objective == d.objective) ||
                    (child.held && child.order.stance == d.stance && child.order.objective == d.objective)) add(int(i), d);
            }
        }
        if (!op.members.empty()) book.push_back(std::move(op));
        // Keep the last twelve signatures and any older operations still in progress.
        if (book.size() > 12) {
            auto end = book.end() - 12;
            book.erase(std::remove_if(book.begin(), end, [](const Plan& p) { return !p.live(); }), end);
        }
    }

    std::vector<const Plan*> update(const campaign::Campaign& c, uint8_t me) {
        std::vector<const Plan*> closed;
        for (auto& op : book) if (op.live()) {
            for (auto& a : op.members) if (a.live()) observe(a, op.start, c, me);
            if (!op.live()) closed.push_back(&op);
        }
        return closed;
    }

    static void observe(Member& a, int start, const campaign::Campaign& c, uint8_t me) {
        using campaign::Hq;
        if (size_t(a.command) >= c.hqs.size() || c.hqs[size_t(a.command)].nation != me) {
            a.observe(Member::Replaced, 0, c.hour);
            return;
        }
        const auto& q = c.hqs[size_t(a.command)];
        if (q.prepared && q.plan_.objective == a.target) return;
        const bool same = q.held && q.order.stance == campaign::Stance::Attack && q.order.objective == a.target;
        // During transmission the phase still describes the previous order.
        const bool taken = size_t(a.target) < c.owner.size() && c.friends(me, c.owner[size_t(a.target)]);
        if (course(q, a.target)) {
            if (a.expected < 0 && q.due >= start) a.expected = q.due;
            if (q.wants == Hq::HeldUp) a.setback = Hq::Held;
            a.observe(taken ? Member::Reached : q.wants == Hq::HeldUp ? Member::Blocked : Member::Active, q.cost, c.hour);
            return;
        }
        if (same && (q.orderIn >= 0 || (q.runs && q.running.objective != a.target))) return;
        if (same && q.running.objective == a.target) {
            if (a.expected < 0 && q.by >= start) {
                a.expected = q.by;
                a.expectedLoss = std::max(0, q.reckoned - a.baseline);
            }
            if (q.phase == Hq::Stands) a.setback = q.ended;
        }
        if (q.total < a.baseline) a.baseline = 0;
        a.observe(taken ? Member::Reached : !same ? Member::Replaced :
                  q.phase == Hq::Stands || q.phase == Hq::Halted ? Member::Blocked : Member::Active, same || taken ? q.total : 0, c.hour);
    }

    void write(std::ostream& out) const {
        for (auto& op : book) {
            out << "operation2 " << op.serial << ' ' << op.start << ' ' << op.members.size();
            for (auto& a : op.members) out << ' ' << a.command << ' ' << a.target << ' ' << a.baseline << ' ' << a.loss << ' ' << int(a.state)
                << ' ' << a.finished << ' ' << a.expected << ' ' << a.expectedLoss << ' ' << a.setback;
            out << '\n';
        }
    }

    void read(std::istream& in, const campaign::Campaign& c, uint8_t me, bool extended = false) {
        Plan op{};
        size_t count;
        if (!(in >> op.serial >> op.start >> count) || op.serial < next() || op.serial > 10000000 ||
            op.start < 0 || op.start > c.hour || !count || count > c.hqs.size() || book.size() >= c.hqs.size() + 12) return;
        while (count--) {
            Member a{};
            int state;
            if (!(in >> a.command >> a.target >> a.baseline >> a.loss >> state) ||
                size_t(a.command) >= c.hqs.size() || c.hqs[size_t(a.command)].nation != me ||
                a.target < 0 || !c.ground || size_t(a.target) >= c.ground->size() ||
                a.baseline < 0 || a.loss < 0 || state < 0 || state > Member::Replaced) return;
            a.state = Member::State(state);
            if (extended) {
                if (!(in >> a.finished >> a.expected >> a.expectedLoss >> a.setback) ||
                    a.finished < -1 || a.finished > c.hour || (a.finished >= 0 && (a.live() || a.finished < op.start)) ||
                    (a.expected != -1 && a.expected < op.start) || a.expectedLoss < -1 ||
                    a.setback < 0 || a.setback >= campaign::Hq::kEnds) return;
            }
            op.members.push_back(a);
        }
        book.push_back(std::move(op));
    }
};
} // namespace ui
