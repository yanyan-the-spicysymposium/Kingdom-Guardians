#pragma once
#include "Enemy.hpp"
#include "GameConfig.hpp"
#include "GameMap.hpp"
#include "GameState.hpp"
#include "MapAssets.hpp"
#include "Projectile.hpp"
#include <raylib.h>
#include <vector>

// One placed tower. Position is in MAP space.
class Tower {
public:
    Tower(MapType map, int line, Vector2 position);

    void Update(float dt, const std::vector<Enemy>& enemies, ProjectileManager& projectiles);

    Vector2     GetPosition() const { return m_pos; }
    int         GetLine() const { return m_line; }              // 0..2
    int         GetLevel() const { return m_levelIndex + 1; }   // 1..3
    const char* GetName() const;                                // name for the current level
    float       GetRange() const;
    const TowerStats& GetStats() const;

    // Upgrades (three levels only)
    bool        CanUpgrade() const { return m_levelIndex < TowerLevelCount - 1; }
    int         GetUpgradeCost() const;                         // 0 at max level
    const char* GetNextName() const;                            // "" at max level
    const TowerStats* GetNextStats() const;                     // nullptr at max level
    void        Upgrade();

    void Draw(const GameMap& map, const MapAssets& assets) const;
    void DrawRange(const GameMap& map) const;

private:
    const Enemy* FindTarget(const std::vector<Enemy>& enemies) const;

    MapType m_map;
    int     m_line;
    int     m_levelIndex = 0;   // 0 = Level 1
    Vector2 m_pos;
    float   m_cooldown = 0.0f;  // seconds until the next shot
    float   m_recoil   = 0.0f;  // > 0 for a moment after firing (little kick animation)
    float   m_glow     = 0.0f;  // > 0 for a moment after an upgrade
};