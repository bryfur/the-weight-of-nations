#pragma once
#include <string_view>
namespace strategikon::profile {
inline constexpr char terrain[9] = "WW2MAP1";
inline constexpr int borderDay = 1339, musicSeed = 1936;
inline constexpr char sea[9] = "WW2SEA01";
inline constexpr char vectors[9] = "WW2VEC1";
inline constexpr char network[9] = "WW2NET3";
inline constexpr char tunnels[9] = "WW2LIN1";
inline constexpr char land[9] = "WW2LAND1";
inline constexpr char font[9] = "WW2FNT1";
inline constexpr char models[9] = "WW2MODEL";
inline constexpr char streets[] = "data/map/streets_1939.tsv";
inline constexpr char patrolBasin[] = "Atlantic";
inline constexpr bool article(std::string_view n) {
    return n.starts_with("United") || n == "Netherlands" || n == "Soviet Union";
}
#define STRATEGIKON_ENV "WW2_"
#define STRATEGIKON_SAVE "WW2SAVE"
}
