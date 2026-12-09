#include "GameConfig.hpp"
#include <algorithm>
#include <cstddef>

namespace {
    const std::array<MapConfig, MapCount> kConfigs = {{
        // FOREST   
        {
            "Easy", 1, 50,
            {{50, 100, 150}},
            {{30, 60}},
            "assets/audio/music/Forest BG.mp3",
            {{
                {{"Ironmaw", "Goldband Thunder", "Emberwake Siege"}},
                {{"Oakwath Post", "Stonewatch Perch", "Sunhawk Bastion"}},
                {{"Azure Spire", "Twilight Prism", "Umbal Orb"}}
            }},
            {{"Mossgel", "Snikk", "High Orc"}}                      // easy, medium, BOSS
        },
        // DESERT  
        {
            "Medium", 2, 100,
            {{75, 150, 225}},
            {{60, 110}},
            "assets/audio/music/Desert BG.mp3",
            {{
                {{"Sunscar Cannon", "Dune Scorcher", "Emberwake Siege Cannon"}},
                {{"Sandstalker nest", "Sandstalker Bastion", "Sunhawk Bastion"}},
                {{"Oasis obelisk", "Mirage Obelisk", "Unbal Orb Sanctum"}}
            }},
            {{"Dust Stinger", "Sahara Horned Viper", "Dustwrap Mummy"}}   // easy, medium, BOSS
        },
        // DEVIL    
        {
            "Hard", 3, 150,
            {{100, 200, 300}},
            {{90, 160}},
            "assets/audio/music/Devil BG.mp3",
            {{
                {{"Cinder Cannon", "Emberforge Cannon", "Twin Inferno Mortar"}},
                {{"Ashen Watch", "Cinderfall Garrison", "Brimstone Citadel"}},
                {{"Hellfire Spire", "Infernal Obelisk", "Hellstar Sphere"}}
            }},
            {{"Lava jelly", "cinderscamp", "ashen_brute"}}          // easy, medium, BOSS
        }
    }};

    // [line][level]: damage, range, fireInterval, projectileSpeed, splashRadius
    const std::array<std::array<TowerStats, TowerLevelCount>, TowerLineCount> kTowerStats = {{
        {{ {30.0f, 105.0f, 1.6f, 240.0f, 28.0f},
           {45.0f, 115.0f, 1.4f, 240.0f, 32.0f},
           {70.0f, 130.0f, 1.2f, 240.0f, 38.0f} }},
        {{ { 8.0f, 130.0f, 0.6f, 380.0f,  0.0f},
           {14.0f, 145.0f, 0.5f, 380.0f,  0.0f},
           {22.0f, 165.0f, 0.4f, 380.0f,  0.0f} }},
        {{ {16.0f, 110.0f, 1.0f, 280.0f, 18.0f},
           {26.0f, 120.0f, 0.9f, 280.0f, 20.0f},
           {40.0f, 135.0f, 0.75f, 280.0f, 26.0f} }}
    }};

    // health, kingdom damage, reward, speed, radius
    const std::array<EnemyStats, 3> kEnemyStats = {{
        { 60.0f,  5, Rules::RewardEasy,      60.0f, 11.0f},   // easy: unchanged
        {180.0f, 10, Rules::RewardDifficult, 50.0f, 12.0f},   // medium: a bit higher (was 150)
        {900.0f, 25, Rules::RewardBoss,      35.0f, 18.0f}    // boss: much higher (was 600)
    }};

    const std::array<BossStats, 6> kBossStats = {{
        {"SCORPION TYRANT",    2500.0f, 100, 1000, 30.0f, 0.25f, 73.0f,  94.0f, 2, 4.0f},
        {"SUN PHARAOH",        5000.0f, 200, 3000, 36.0f, 0.40f, 48.0f,  96.0f, 2, 4.0f},
        {"ELDER TREANT",       2500.0f, 100, 1000, 30.0f, 0.25f, 53.0f, 106.0f, 2, 3.5f},
        {"IRONFANG WARLORD",   5000.0f, 200, 3000, 36.0f, 0.40f, 49.0f,  98.0f, 2, 4.5f},
        {"CERBERUS",           2500.0f, 100, 1000, 30.0f, 0.25f, 70.0f, 100.0f, 2, 5.0f},
        {"INFERNAL OVERLORD",  5000.0f, 300, 5000, 30.0f, 0.50f, 57.0f, 108.0f, 2, 4.0f}
    }};
}

const MapConfig& GetMapConfig(MapType map) {
    return kConfigs[static_cast<std::size_t>(map)];
}

const TowerStats& GetTowerStats(int line, int level) {
    const auto l = static_cast<std::size_t>(std::clamp(line, 0, TowerLineCount - 1));
    const auto v = static_cast<std::size_t>(std::clamp(level, 0, TowerLevelCount - 1));
    return kTowerStats[l][v];
}

const EnemyStats& GetEnemyStats(int kind) {
    return kEnemyStats[static_cast<std::size_t>(std::clamp(kind, 0, 2))];
}

const BossStats& GetBossStats(BossType type) {
    const int index = static_cast<int>(type) - 1;
    return kBossStats[static_cast<std::size_t>(std::clamp(index, 0, 5))];
}