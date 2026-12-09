#pragma once
#include "Enemy.hpp"
#include "GameMap.hpp"
#include "GameState.hpp"
#include "MapAssets.hpp"
#include "Projectile.hpp"
#include "Tower.hpp"
#include <cstddef>
#include <raylib.h>
#include <vector>

// Owns every placed tower and knows which slots are taken.
class TowerManager {
public:
    void Reset(MapType map, const std::vector<Vector2>& slots);   // new game

    void Update(float dt, const std::vector<Enemy>& enemies, ProjectileManager& projectiles);

    int     FindSlotAt(const GameMap& map, Vector2 mouseScreen) const;    // FREE slot or -1
    int     FindTowerAt(const GameMap& map, Vector2 mouseScreen) const;   // placed tower or -1
    Vector2 SlotPosition(int slotIndex) const { return m_slots[static_cast<std::size_t>(slotIndex)]; }
    void    Place(int slotIndex, int line);

    const Tower& GetTower(int index) const { return m_towers[static_cast<std::size_t>(index)]; }
    void         UpgradeTower(int index);
    void         MaximizePlacedTowers();

    // Draws the + markers on free slots, then the towers
    void Draw(const GameMap& map, const MapAssets& assets, int hoveredSlot,
              int selectedSlot, int selectedTower, bool showRanges) const;

    std::size_t TowerCount() const { return m_towers.size(); }

private:
    MapType              m_map = MapType::FOREST;
    std::vector<Vector2> m_slots;    // our own copy
    std::vector<bool>    m_taken;
    std::vector<Tower>   m_towers;
};