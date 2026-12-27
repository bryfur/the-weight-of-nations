#pragma once
#include "campaign.hpp"
#include <span>

namespace campaign {
// The hourly rebuild and every move maintain the same occupancy index.
// Its only writable state is the index and each opponent's threat field.
struct PositionIndex {
    const Ground& ground;
    std::span<const Nation> nations;
    std::span<const int> participants;
    std::vector<int16_t>& slots;
    std::vector<int>& occupied;
    std::vector<std::vector<int>>& stacks;
    std::span<Paged<uint8_t>> threats;

    void rebuild(std::span<const Unit> units);
    void move(int id, Unit& unit, int cell);
private:
    std::vector<int>& at(int cell);
    void mark(const Unit& unit, int by);
};

// Decisions read the current board. Only the caller can commit a change,
// apply damage, issue reports or enlist a unit.
struct Territory {
    int width, height;
    std::span<const uint8_t> owners;
    std::span<const Nation> nations;
    std::span<const int> participants;

    uint8_t recipient(int cell, uint8_t liberator, uint8_t legal) const;
    using Claim = Campaign::Claim;
    std::vector<Claim> occupation(std::span<const Claim> previous,
                                std::span<const Unit> troops,
                                std::span<const std::vector<int>> stacks,
                                const std::function<void(int, uint8_t)>& capture) const;
private:
    bool allied(uint8_t a, uint8_t b) const { return a == b || nations[a].friends.has(b); }
    bool near(int cell, int nation) const;
};

int garrisonType(std::span<const Type> types, uint8_t nation);
void recordLosses(int day, std::span<const Nation> nations, std::span<const int> participants,
                  std::vector<Toll>& ledger);
}
