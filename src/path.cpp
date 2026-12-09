#include "Path.hpp"
#include <array>
#include <cstddef>

namespace {

    // First point = entrance, last point = castle door.

    // ---------------- FOREST: 1 entrance ----------------
    const std::vector<WaypointPath> kForestPaths = {
        {
            {-15, 112}, {40, 125},  {100, 145}, {160, 168}, {230, 168}, {300, 150},
            {355, 130}, {400, 130}, {430, 155}, {430, 190}, {405, 215}, {340, 235},
            {250, 240}, {160, 232}, {115, 255}, {100, 295}, {110, 335}, {160, 345},
            {240, 335}, {320, 320}, {385, 340}, {450, 352}, {510, 340}, {555, 295},
            {585, 245}, {603, 195}
        }
    };

    const std::vector<Vector2> kForestSlots = {
        {97, 101}, {235, 127}, {363, 179}, {73, 214}, {172, 277},
        {385, 277}, {490, 277}, {318, 357}, {201, 381}, {557, 358}
    };

    // ---------------- DESERT: 2 entrances ----------------
    const std::vector<WaypointPath> kDesertPaths = {
        // Entrance 1: top road, over the top bridge
        {
            {-10, 124}, {58, 125}, {116, 129}, {173, 133}, {212, 123}, {239, 96},
            {270, 69},  {300, 62}, {354, 64},  {385, 64},  {424, 65},  {462, 77},
            {485, 108}, {508, 139}, {545, 166}, {585, 175}, {624, 169}, {647, 160}
        },
        // Entrance 2: bottom road, over the bottom bridge
        {
            {-10, 302}, {46, 293},  {89, 270},  {127, 246}, {173, 237}, {231, 246},
            {266, 277}, {293, 308}, {327, 325}, {381, 327}, {424, 326}, {500, 318},
            {558, 285}, {601, 250}, {635, 223}, {655, 193}, {655, 169}, {647, 160}
        }
    };

    const std::vector<Vector2> kDesertSlots = {
        {44, 77},   {173, 89},  {303, 111}, {532, 111}, {186, 187}, {569, 228},
        {696, 243}, {322, 277}, {186, 290}, {59, 342},  {393, 381}
    };

    // ---------------- DEVIL: 3 entrances ----------------
    // All three roads meet at the pentagram (531, 215), then run to the castle door.
    const std::vector<WaypointPath> kDevilPaths = {
        // Entrance 1: top gate
        {
            {-4, 44},   {127, 44},  {231, 44},  {231, 94},  {354, 94},  {354, 40},
            {531, 40},  {531, 215}, {647, 215}, {654, 169}
        },
        // Entrance 2: the demon's mouth. 
        {
            {95, 210},  {177, 210}, {177, 152}, {266, 152}, {266, 231},
            {381, 231}, {381, 152}, {462, 152}, {462, 215}, {531, 215}, {647, 215},
            {654, 169}
        },
        // Entrance 3: bottom gate
        {
            {-4, 375},  {115, 375}, {177, 375}, {177, 308}, {266, 308}, {266, 379},
            {418, 379}, {418, 304}, {531, 304}, {531, 215}, {647, 215}, {654, 169}
        }
    };

    // One slot on each glowing lava pool
    const std::vector<Vector2> kDevilSlots = {
        {311, 58},  {391, 74},  {494, 69},  {80, 82},   {245, 123}, {389, 123}, {221, 199},
        {497, 182}, {420, 198}, {418, 261}, {585, 275}, {71, 342},  {225, 361}, {470, 339}
    };

    const std::array<const std::vector<WaypointPath>*, MapCount> kPaths = {
        &kForestPaths, &kDesertPaths, &kDevilPaths
    };
    const std::array<const std::vector<Vector2>*, MapCount> kSlots = {
        &kForestSlots, &kDesertSlots, &kDevilSlots
    };
}

const std::vector<WaypointPath>& GetPaths(MapType map) {
    return *kPaths[static_cast<std::size_t>(map)];
}

const std::vector<Vector2>& GetTowerSlots(MapType map) {
    return *kSlots[static_cast<std::size_t>(map)];
}