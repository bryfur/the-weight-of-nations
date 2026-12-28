// What he has begun, in the order in which it is served, each with the day the economy reckons it is finished and what it takes from everything else; and one line for a thing
// that can be begun. The economy itself does the reckoning (nation::foresee): nothing here promises anything it does not say. Never among it: forced labour, plunder,
// persecution (docs/economy.md).
#include "economy.hpp"
#include "campaign/campaign.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>

namespace ui {
using nation::Work;
// Keep the order in pencil until the player returns to the ministry and signs it.
void Ui::siteOpen(app::Game& g, const std::string& id) {
    auto& w = works_;
    if (w.towns.empty() || !w.orders.count(id)) return;
    if (w.siting.empty()) {
        w.siting = id, w.site = w.orders.at(id).place;
        w.siteTop = int(std::find(w.towns.begin(), w.towns.end(), w.site) - w.towns.begin());
        w.backX = lookX_, w.backY = lookY_, w.backDist = lookDist_;
    }
    Spot lo = spot(g, w.site), hi = lo;
    for (int cell : w.towns) {
        const Spot t = spot(g, cell);
        lo.x = std::min(lo.x, t.x), lo.y = std::min(lo.y, t.y);
        hi.x = std::max(hi.x, t.x), hi.y = std::max(hi.y, t.y);
    }
    const double dist = std::max({360e3, (hi.x - lo.x) * 1.25, (hi.y - lo.y) * 1.6});
    g.lookAt((lo.x + hi.x) / 2 - dist * 0.19, (lo.y + hi.y) / 2, dist);
    sound::play(sound::Cue::Slide);
}
void Ui::siteClose(app::Game& g, bool accept) {
    auto& w = works_;
    if (accept && w.orders.count(w.siting) && std::find(w.towns.begin(), w.towns.end(), w.site) != w.towns.end()) {
        auto& order = w.orders.at(w.siting);
        order.place = w.site;
        (order.kind == Work::Raise ? w.trainingTown : w.factoryTown) = w.site;
        g.report(w.siting + " site: " + g.war->townAt(w.site));
    }
    w.siting.clear();
    g.lookAt(w.backX, w.backY, w.backDist);
    sound::play(sound::Cue::Pencil);
}
void Ui::siteMap(Paint& p, app::Game& g) {
    auto& w = works_;
    const auto& order = w.orders.at(w.siting);
    const auto& c = *g.war;
    const auto& eco = booksOf(g)->economy;
    const bool train = order.kind == Work::Raise;
    const float s = p.s, x = 28 * s, right = 274 * s, step = 24 * s;
    const int room = std::max(1, int((p.v.h - 236 * s) / step));
    const int count = int(w.towns.size());
    w.siteTop = std::clamp(w.siteTop, 0, std::max(0, count - room));
    auto scroll = [this](int d) { works_.siteTop -= d; };
    auto zoom = [this, &g](int d) {
        Spot at;
        if (!view_ || !view_->pick(mx_, my_, at.x, at.y)) return;
        const double dist = std::clamp(lookDist_ * (d > 0 ? 0.72 : 1.4), 100e3, 3e6);
        const double scale = dist / lookDist_;
        g.lookAt(at.x + (lookX_ - at.x) * scale, at.y + (lookY_ - at.y) * scale, dist);
    };
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, zoom});
    hots_.push_back({{0, 0, right + 16 * s, p.v.h}, {}, scroll});
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x111827, 36));
    auto select = [this, &g, room](int i, bool focus) {
        auto& q = works_;
        q.site = q.towns[size_t(i)];
        q.siteTop = std::clamp(q.siteTop, i - room + 1, i);
        if (focus) {
            const Spot t = spot(g, q.site);
            g.lookAt(t.x - 90000, t.y, 480e3);
        }
        sound::play(sound::Cue::Pencil);
    };
    const float top = 106 * s, foot = top + step * float(std::min(count, room));
    std::vector<int> factories(size_t(count), 0), training(size_t(count), 0);
    for (const auto& job : eco.works()) if (job.place >= 0) {
        const auto at = std::find(w.towns.begin(), w.towns.end(), job.place);
        if (at == w.towns.end()) continue;
        const auto i = size_t(at - w.towns.begin());
        if (job.kind == Work::Floor) ++factories[i];
        if (job.kind == Work::Raise && job.done < 0) ++training[i];
    }
    // Draw the selected pin last so it stays legible in dense industrial districts.
    for (bool selected : {false, true}) for (int i = 0; i < count; ++i) {
        const int cell = w.towns[size_t(i)];
        if ((cell == w.site) != selected) continue;
        const Pixel a = p.at(spot(g, cell));
        if (!a.ok || a.x < right + 32 * s || a.x > p.v.w - 14 * s || a.y < 16 * s || a.y > p.v.h - 14 * s) continue;
        const Rect hit{a.x - 12 * s, a.y - 12 * s, a.x + 12 * s, a.y + 12 * s};
        const bool lit = selected || over(hit);
        const auto ink = selected ? kRed : kBlue;
        p.t.disc(a.x, a.y, (lit ? 13 : 10) * s, lit ? ink : kPaper, ink);
        glyph(p, a.x, a.y, train ? Sign::Recruit : Sign::Works, lit ? kCream : ink, lit ? ink : kPaper);
        if (lit) {
            const std::string name = c.townAt(cell);
            const float half = p.t.width(name, {14 * s, 0, 0, 0.012f, Text::Sign}) / 2 + 9 * s;
            const float cx = std::min(p.v.w - half, std::max(right + 20 * s + half, a.x)), cy = a.y + (a.y < 48 * s ? 28 : -28) * s;
            p.t.box(cx - half, cy - 11 * s, cx + half, cy + 11 * s, ink);
            p.sign(cx, cy + 5 * s, name, 14, kCream, Centre);
        }
        hots_.push_back({hit, [select, i] { select(i, false); }, zoom, "site:pin:" + c.townAt(cell)});
    }
    p.t.paper(12 * s, 12 * s, right + 16 * s, foot + 114 * s, kPaper, 7 * s, s, 41);
    p.title(x, 46 * s, train ? "Training town" : "Factory site", 24);
    button(p, {right - 76 * s, 24 * s, right, 48 * s}, "Fit map", 0, false, [this, &g] { siteOpen(g, works_.siting); }, kInk, "site:fit");
    p.sign(x, 68 * s, fits(p, train ? nation::title(*eco.data, order) : kShopName[order.what], 14, right - x), 14, kBlue);
    p.sign(x, 92 * s, "Pick a town or pin. Scroll to zoom.", 13, kFaint);
    p.sign(right, 92 * s, say("%d-%d / %d", w.siteTop + 1, std::min(count, w.siteTop + room), count), 12, kFaint, Right);
    int chosen = 0;
    for (int i = 0; i < count; ++i) {
        const int cell = w.towns[size_t(i)];
        const bool on = cell == w.site;
        if (on) chosen = i;
        if (i < w.siteTop || i >= w.siteTop + room) continue;
        const float y = top + step * float(i - w.siteTop);
        const Rect row{x - 6 * s, y, right + 6 * s, y + step};
        if (on || over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, on ? kBlue : kWash);
        const auto ink = on ? kCream : kInk;
        p.sign(x, y + 16 * s, fits(p, c.townAt(cell), 14, right - x - 70 * s), 14, ink);
        if (factories[size_t(i)]) glyph(p, right - 53 * s, y + 12 * s, Sign::Works, ink, kPaper);
        if (training[size_t(i)]) glyph(p, right - 32 * s, y + 12 * s, Sign::Recruit, ink, kPaper);
        if (c.ground->rail[size_t(cell)]) p.sign(right, y + 16 * s, "rail", 11, ink, Right);
        hots_.push_back({row, [select, i] { select(i, true); }, scroll, "site:town:" + c.townAt(cell)});
    }
    p.t.box(x, foot + 5 * s, right, foot + 6 * s, kRule);
    p.sign(x, foot + 25 * s, fits(p, c.townAt(w.site), 16, right - x), 16, kBlue);
    p.sign(x, foot + 44 * s, say("%d factory projects, %d units training", factories[size_t(chosen)], training[size_t(chosen)]), 13);
    p.sign(x, foot + 62 * s, train ? say("%d weeks until trained if supplied", eco.data->types[size_t(order.what)].weeks) : "Losing this town disrupts production.", 12, kFaint);
    button(p, {x, foot + 74 * s, x + 84 * s, foot + 100 * s}, "Cancel", 0, false, [this, &g] { siteClose(g, false); }, kInk, "site:cancel");
    button(p, {x + 94 * s, foot + 74 * s, right, foot + 100 * s}, "Use this town", 0, false, [this, &g] { siteClose(g, true); }, kBlue, "site:choose");
}

campaign::Country* Ui::booksOf(const app::Game& g) const { return g.war ? g.war->books(g.nation) : nullptr; }
nation::Outlook Ui::ahead(const campaign::Country& k, const nation::Economy& e, int days, std::vector<nation::Month>* course) const {
    if (const int today = k.economy.today(); earlyDay_ != today) earlyDay_ = today, early_ = nation::soon(*k.files, k.economy, k.asked, today - (k.economy.warSince() ? k.economy.warSince() : k.files->data->begins));
    return nation::foresee(*k.files, e, k.following != 0, days, early_, course);
}
std::string Ui::townOf(const app::Game& g, const Work& w) { return size_t(w.place) < g.war->owner.size() && g.war->friends(g.nation, g.war->owner[size_t(w.place)]) ? g.war->townAt(w.place) : ""; }
static std::string soon(int days) { return days < 14 ? days == 1 ? "a day" : say("%d days", days) : days < 100 ? say("%d weeks", (days + 3) / 7) : say("%d months", (days + 15) / 30); }

std::string Ui::fits(Paint& p, std::string t, float size, float room, bool typed) const {
    const Text::Style st{size * p.s, 0, 0, typed ? 0 : 0.012f, typed ? Text::Typewriter : Text::Sign};
    if (p.t.width(t, st) <= room) return t;
    while (t.size() > 4 && p.t.width(t + "\u2026", st) > room) chop(t);
    return t + "\u2026";
}
void Ui::nib(Paint& p, Rect r, int way, std::function<void()> click, const std::string& name, const char* hint) {
    const float s = p.s;
    const bool hot = click && over(r);
    const uint32_t ink = !click ? alpha(kFaint, 0.3f) : hot ? kBlue : kInk;
    if (hot) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kBlue, 0.13f)), hint_ = hint;
    const float cx = (r.x0 + r.x1) / 2, cy = (r.y0 + r.y1) / 2, a = 4.5f * s, t = 1.7f * s;
    if (way == -1 || way == 1) p.t.line(cx - a, cy - float(way) * a * 0.5f, cx, cy + float(way) * a * 0.6f, t, ink), p.t.line(cx, cy + float(way) * a * 0.6f, cx + a, cy - float(way) * a * 0.5f, t, ink);
    else if (way == 0) p.cross(cx, cy, a * 0.85f, t, ink);
    else if (way <= 3) { p.t.line(cx - a, cy, cx + a, cy, t, ink); if (way == 3) p.t.line(cx, cy - a, cx, cy + a, t, ink); }
    else { const float f = way == 4 ? -1.0f : 1.0f; p.t.line(cx - f * a * 0.5f, cy - a, cx + f * a * 0.6f, cy, t, ink), p.t.line(cx + f * a * 0.6f, cy, cx - f * a * 0.5f, cy + a, t, ink); }
    hots_.push_back({r, std::move(click), {}, name});
}

// ---- Begun ----------------------------------------------------------------------------------------------------
// A line each, in the order in which they are served: how far it is, its day, up or down, stop. What it takes from everything else is said to whoever points at it.
float Ui::begunRows(Paint& p, app::Game& g, float x, float y, float e, float foot, bool divisions) {
    campaign::Country* k = booksOf(g);
    const nation::Economy& eco = k->economy;
    const nation::Data& d = *k->files->data;
    auto& q = works_;
    const float s = p.s, l = std::max(1.0f, s), row = 25 * s, y0 = y;
    const int today = g.war->hour / 24;
    auto change = [this](auto what) { return [this, what] { what(), changed(), sound::play(sound::Cue::Pencil); }; };
    int place = 0, left = 0;
    for (auto& w : eco.works()) left += w.done < 0 && (w.kind <= Work::Turn) == divisions;
    if (!left || y + row > foot) return 0;
    if (!divisions) p.t.box(x, y, e, y + l, alpha(kRule, 0.9f)), p.sign(x, y + 15 * s, "Ordered", 12, kFaint), y += 18 * s;
    for (auto& w : eco.works()) if (w.done < 0) {
        const int n = place++;
        if ((w.kind <= Work::Turn) != divisions) continue;
        if (y + (left > 1 ? 2 : 1) * row > foot + 2 * s && left > 1) { p.sign(x, y + 16 * s, say("and %d more", left), 13, kFaint), y += row; break; }
        --left;
        const Rect at{x - 6 * s, y, e + 4 * s, y + row - 1 * s};
        const bool near = over(at);
        if (near) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.06f));
        const int day = q.as.day(w.id), done = nation::share(eco, w);
        const bool late = w.promised > 0 && (day < 0 || day > w.promised + 2);
        const float nibs = e - 54 * s, bar1 = nibs - 122 * s, bar0 = bar1 - 88 * s;
        const auto town = w.kind == Work::Floor || w.kind == Work::Raise ? townOf(g, w) : "";
        p.sign(x, y + 17 * s, fits(p, nation::title(d, w) + (town.empty() ? "" : " in " + town), 14, bar0 - x - 10 * s), 14, kBlue);
        p.t.box(bar0, y + 9 * s, bar1, y + 17 * s, alpha(kInk, 0.12f)), p.t.box(bar0, y + 9 * s, bar0 + (bar1 - bar0) * float(done) / 1000, y + 17 * s, kBlue);
        p.sign(nibs - 8 * s, y + 17 * s, day < 0 ? "not within a year" : nation::dayWords(day), 13.5f, late || day < 0 ? kRed : kInk, Right);
        const bool located = (w.kind == Work::Floor || w.kind == Work::Raise) && size_t(w.place) < g.war->owner.size();
        std::function<void()> locate;
        if (located) locate = [this, &g, cell = w.place] {
            works_.open = false;
            const Spot t = spot(g, cell);
            g.lookAt(t.x, t.y, 400e3);
            if (!g.supplyShown) g.press.push_back(SDLK_F6);
            g.report("show site: " + g.war->townAt(cell));
        };
        hots_.push_back({at, locate, {}, say("build:row:%d", n + 1)});
        if (near) {
            std::string how;
            if (w.kind == Work::Raise || w.kind == Work::Turn) {
                const nation::Lack lack = nation::lacks(eco, w.formation);
                const auto& f = eco.formations()[size_t(w.formation)];
                const std::string town = townOf(g, w);
                how = (town.empty() ? "" : "At " + town + ": ") + (f.men > 0 ? thousands(f.men) + " men. " : "") + (lack.text.empty() ? say(day < 0 ? "The instructors are busy with the divisions before it" : "%d weeks of training to come", std::max(1, (day < 0 ? 365 : day - today) + 6) / 7) : "Short of " + lack.text);
            } else if (w.kind == Work::Pieces) how = thousands(w.made / 1000) + " are made";
            else if (w.kind == Work::Store) how = thousands(w.made / 1000000 * 1000) + " tonnes laid by";
            else how = w.made >= w.amount ? "The steel is there; the buildings are going up" : say("%d %% of its steel is there", int(w.made * 100 / std::max<int64_t>(1, w.amount)));
            if (w.kind == Work::Floor && !town.empty()) how = town + ". " + how;
            if (late) how += ". First planned for " + nation::dayWords(w.promised);
            if (located) how += ". Click to show on map";
            const auto t = q.takes.find(w.id);
            tip(at, how, t == q.takes.end() ? Signs{} : costs(t->second), t != q.takes.end());
        }
        const float b0 = y + 2 * s, b1 = y + row - 3 * s;
        const int id = w.id;
        nib(p, {nibs, b0, nibs + 18 * s, b1}, -1, n ? std::function<void()>(change([k, id] { k->economy.rank(id, -1); })) : nullptr, say("build:up:%d", n + 1), "Serve it earlier");
        nib(p, {nibs + 18 * s, b0, nibs + 36 * s, b1}, 1, n + 1 < eco.running() ? std::function<void()>(change([k, id] { k->economy.rank(id, 1); })) : nullptr, say("build:down:%d", n + 1), "Serve it later");
        nib(p, {nibs + 36 * s, b0, nibs + 54 * s, b1}, 0, w.kind == Work::Turn ? nullptr : std::function<void()>(change([k, id, &g] { g.report("stopped: " + nation::title(*k->files->data, *std::find_if(k->economy.works().begin(), k->economy.works().end(), [&](auto& v) { return v.id == id; }))), k->economy.stop(id); })), say("build:stop:%d", n + 1), w.kind == Work::Turn ? "It has handed in its old weapons and cannot go back" : w.kind == Work::Raise ? "Stop: its men and weapons go back to the depots" : w.kind == Work::Floor && w.made > 0 ? "Stop: whatever has its steel already is still built" : "Stop: what has been made is kept");
        y += row;
    }
    return y - y0;
}

// ---- One thing that can be begun --------------------------------------------------------------------------------
// Two lines and a button: what and how many, the day and how much sooner than without his word, and what it costs. Gives the height it took.
float Ui::orderRow(Paint& p, app::Game& g, float x, float y, float e, const std::string& id, Work start, const std::string& word) {
    campaign::Country* k = booksOf(g);
    const nation::Economy& eco = k->economy;
    const nation::Data& d = *k->files->data;
    const float s = p.s, y0 = y;
    auto at = works_.orders.find(id);
    if (at == works_.orders.end() || at->second.kind != start.kind || at->second.what != start.what || (start.kind <= Work::Turn && at->second.amount != start.amount) || (start.kind == Work::Turn && at->second.formation != start.formation)) at = works_.orders.insert_or_assign(id, start).first;
    Work& w = at->second;
    if (w.kind == Work::Turn) w.number = start.number;
    const bool train = w.kind == Work::Raise;
    const int preferred = train ? works_.trainingTown : w.kind == Work::Floor ? works_.factoryTown : -1;
    const bool unavailable = preferred >= 0 && std::find(works_.towns.begin(), works_.towns.end(), preferred) == works_.towns.end();
    if ((w.kind == Work::Floor || train) && (!works_.towns.empty() || unavailable)) {
        if (preferred >= 0 && !unavailable) w.place = preferred;
        const std::string label = unavailable ? g.war->townAt(preferred) + " unavailable" : (train ? "Train in " : "Build in ") + townOf(g, w) + (train ? say("   /   %d weeks", d.types[size_t(w.what)].weeks) : "");
        const float width = e - x - 108 * s;
        p.sign(x, y + 16 * s, fits(p, label, 14, width), 14, unavailable ? kRed : kBlue);
        if (!works_.towns.empty()) button(p, {e - 104 * s, y, e, y + 23 * s}, "Choose on map", 0, false, [this, &g, id] { siteOpen(g, id); }, kBlue, train ? "raise:town" : "floor:town");
        y += 28 * s;
    }
    if (w.kind == Work::Raise || (w.kind == Work::Turn && w.number <= 0)) w.number = g.war->number(g.nation, w);
    const bool same = (w.kind == Work::Pieces || w.kind == Work::Store) && std::any_of(eco.works().begin(), eco.works().end(), [&](auto& r) { return r.done < 0 && r.kind == w.kind && (r.kind == Work::Store || r.what == w.what); });
    const bool full = eco.running() >= nation::kPlaces && !same;
    std::string name = nation::title(d, w);
    if (w.kind == Work::Turn) for (auto& u : g.war->units) if (u.nation == g.nation && u.formation == w.formation && !u.gone_()) name = u.name + " into " + (nation::noun(d, w)[0] == 'A' || nation::noun(d, w)[0] == 'I' ? "an " : "a ") + nation::noun(d, w);
    name = fits(p, name, 15, e - 78 * s - x - 44 * s);
    p.sign(x, y + 16 * s, name, 15);
    const float after = x + p.t.width(name, {15 * s, 0, 0, 0.012f, Text::Sign}) + 8 * s;
    if (const int64_t step = nation::step(w)) {
        auto by = [this, id](int64_t much) { return [this, id, much] { auto& v = works_.orders[id]; v.amount = std::max<int64_t>(std::llabs(much), v.amount + much), sound::play(sound::Cue::Pencil); }; };
        nib(p, {after, y + 1 * s, after + 18 * s, y + 21 * s}, 2, w.amount > step ? std::function<void()>(by(-step)) : nullptr, "order:less:" + id, "Fewer"), nib(p, {after + 18 * s, y + 1 * s, after + 36 * s, y + 21 * s}, 3, by(step), "order:more:" + id, "More");
    }
    const Trial* t = full || unavailable ? nullptr : &trial("order:" + id + say(":%d:%d:%lld:%d", w.kind, w.what, (long long)w.amount, w.formation), [w](nation::Economy& c) { if (w.kind == Work::Turn) c.recast(w.formation); return c.start(w); });
    button(p, {e - 70 * s, y + 2 * s, e, y + 24 * s}, word.c_str(), 0, false, !t ? std::function<void()>() : [this, id, &g, k, day = t->known ? t->day : -1, known = t->known] {
        const Work mine = works_.orders[id];
        if (const int n = g.war->build(g.nation, mine); n >= 0) {
            if (known) k->economy.promise(n, day);
            const auto town = mine.kind == Work::Floor || mine.kind == Work::Raise ? townOf(g, mine) : "";
            g.report("begun: " + nation::title(*k->files->data, mine) + (town.empty() ? "" : " in " + town) + (day > 0 ? ", " + nation::dayWords(day) : ""));
            sound::play(sound::Cue::Stamp);
        }
        works_.orders.erase(id), changed();
    }, kRed, "order:begin:" + id);
    std::string line;
    Signs all;
    if (unavailable) line = works_.towns.empty() ? "No eligible towns" : "Choose another town on the map";
    else if (full) line = "Five things at a time: stop one to begin another";
    else if (!t->known) line = "...";
    else if (t->day < 0) line = "Not within a year";
    else {
        line = (same ? "With the current order " : "Ready ") + nation::dayWords(t->day);
        if (!same && w.kind == Work::Pieces && t->alone >= 0 && t->alone - t->day >= 3) all.push_back({soon(t->alone - t->day) + " sooner", "", "", true});
        if (!same && w.kind == Work::Pieces && t->alone < 0) all.push_back({"not within a year without it", "", "", true});
    }
    if (t && t->known) for (auto& c : costs(t->takes)) all.push_back(c);
    p.sign(x, y + 34 * s, fits(p, line, 14, e - 76 * s - x), 14, full || unavailable ? kRed : kInk);
    float yy = y + 42 * s;
    if (!all.empty()) yy += signs(p, all, x, yy, e - x, true, 0, 0, nullptr) + 3 * s;
    else if (t && t->known) p.sign(x, yy + 9 * s, "Nothing else gets less because of it", 12, kFaint), yy += 14 * s;

    return yy - y0;
}
}  // namespace ui
