#pragma once
#include "GameState.hpp"
#include <array>

constexpr int TowerLineCount  = 3;   // three tower lines per map
constexpr int TowerLevelCount = 3;   // Basic, Improved, Maximum
constexpr int TotalWaves      = 20;

// Values that are the same on every map
namespace Rules {
    constexpr int KingdomMaxHealth = 100;
    constexpr int RewardEasy       = 15;   // PDF default: 10
    constexpr int RewardDifficult  = 30;   // PDF default: 20
    constexpr int RewardBoss       = 75;   // PDF default: 50
    constexpr int CoinPerHit       = 2;    // coins for every bullet that lands (0 = off)
}

// Everything that differs per map
struct MapConfig {
    const char* difficultyName;
    int         entranceCount;
    int         startCoins;
    std::array<int, TowerLineCount>      towerPrice;    // line 1 / 2 / 3
    std::array<int, TowerLevelCount - 1> upgradeCost;   // L1->L2, L2->L3
    const char* musicPath;
    // towerNames[line][level]. "" means the asset is not ready yet.
    std::array<std::array<const char*, TowerLevelCount>, TowerLineCount> towerNames;
    // Three enemy names: easy, medium, boss. "" means not ready yet.
    std::array<const char*, 3> enemyNames;
};

const MapConfig& GetMapConfig(MapType map);


struct TowerStats {
    float damage;
    float range;
    float fireInterval;       // seconds between shots
    float projectileSpeed;    // map pixels per second
    float splashRadius;       // 0 = hits only its target
};
const TowerStats& GetTowerStats(int line, int level);   // both 0-based

// Combat numbers for one enemy category.
struct EnemyStats {
    float health;
    int   damage;    // damage to the kingdom if it reaches the castle
    int   reward;    // coins when defeated
    float speed;     // map pixels per second
    float radius;    // hit radius in map pixels
};
const EnemyStats& GetEnemyStats(int kind);   // 0 easy, 1 medium, 2 boss

enum class BossType {
    NONE,
    SCORPION_TYRANT,
    SUN_PHARAOH,
    ELDER_TREANT,
    IRONFANG_WARLORD,
    CERBERUS,
    INFERNAL_OVERLORD
};

struct BossStats {
    const char* name;
    float health;
    int damage;
    int reward;
    float speed;
    float defense;
    float radius;
    float spriteHeight;
    int animationFrames;
    float animationSpeed;
};

const BossStats& GetBossStats(BossType type);