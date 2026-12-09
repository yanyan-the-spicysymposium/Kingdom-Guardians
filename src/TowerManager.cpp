#include "TowerManager.hpp"
#include <raymath.h>

namespace {
    constexpr float kSlotPickRadius  = 26.0f;   // map pixels
    constexpr float kTowerPickRadius = 30.0f;
    constexpr float kTowerBodyLift   = 16.0f;   // tower art is centered above its slot
}

void TowerManager::Reset(MapType map, const std::vector<Vector2>& slots) {
    m_map = map;
    m_slots = slots;
    m_taken.assign(slots.size(), false);
    m_towers.clear();
}

void TowerManager::Update(float dt, const std::vector<Enemy>& enemies, ProjectileManager& projectiles) {
    for (Tower& t : m_towers) t.Update(dt, enemies, projectiles);
}

int TowerManager::FindSlotAt(const GameMap& map, Vector2 mouseScreen) const {
    const Vector2 m = map.ToMap(mouseScreen);   // compare in map space
    for (std::size_t i = 0; i < m_slots.size(); ++i) {
        if (!m_taken[i] && CheckCollisionPointCircle(m, m_slots[i], kSlotPickRadius))
            return static_cast<int>(i);
    }
    return -1;
}

int TowerManager::FindTowerAt(const GameMap& map, Vector2 mouseScreen) const {
    const Vector2 m = map.ToMap(mouseScreen);
    int best = -1;
    float bestDist = kTowerPickRadius;
    for (std::size_t i = 0; i < m_towers.size(); ++i) {
        const Vector2 body{m_towers[i].GetPosition().x, m_towers[i].GetPosition().y - kTowerBodyLift};
        const float d = Vector2Distance(m, body);
        if (d <= bestDist) { bestDist = d; best = static_cast<int>(i); }
    }
    return best;
}

void TowerManager::Place(int slotIndex, int line) {
    if (slotIndex < 0) return;
    const auto i = static_cast<std::size_t>(slotIndex);
    if (i >= m_slots.size() || m_taken[i]) return;   // only free, valid slots

    m_taken[i] = true;
    m_towers.emplace_back(m_map, line, m_slots[i]);
}

void TowerManager::UpgradeTower(int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= m_towers.size()) return;
    m_towers[static_cast<std::size_t>(index)].Upgrade();
}

void TowerManager::MaximizePlacedTowers() {
    for (Tower& tower : m_towers)
        while (tower.CanUpgrade()) tower.Upgrade();
}

void TowerManager::Draw(const GameMap& map, const MapAssets& assets, int hoveredSlot,
                        int selectedSlot, int selectedTower, bool showRanges) const {
    // + markers on free slots only (a taken slot shows its tower instead)
    for (std::size_t i = 0; i < m_slots.size(); ++i) {
        if (m_taken[i]) continue;

        const int idx = static_cast<int>(i);
        const bool active = (idx == hoveredSlot || idx == selectedSlot);
        const Vector2 c = map.ToScreen(m_slots[i]);
        const Color gold = active ? Color{255, 235, 120, 255} : Color{255, 215, 0, 255};

        DrawCircleV(c, 24.0f, Color{20, 14, 8, static_cast<unsigned char>(active ? 235 : 175)});
        DrawRing(c, 22.0f, 26.0f, 0.0f, 360.0f, 36, gold);
        const float arm = active ? 13.0f : 11.0f;
        DrawRectangleRec(Rectangle{c.x - arm, c.y - 2.5f, arm * 2.0f, 5.0f}, gold);
        DrawRectangleRec(Rectangle{c.x - 2.5f, c.y - arm, 5.0f, arm * 2.0f}, gold);
    }

    if (showRanges)
        for (const Tower& t : m_towers) t.DrawRange(map);

    // Selected tower: range circle and a gold ring on the ground
    if (selectedTower >= 0 && static_cast<std::size_t>(selectedTower) < m_towers.size()) {
        const Tower& t = m_towers[static_cast<std::size_t>(selectedTower)];
        if (!showRanges) t.DrawRange(map);
        const Vector2 s = map.ToScreen(t.GetPosition());
        const float k = map.GetScale();
        DrawEllipseLines(static_cast<int>(s.x), static_cast<int>(s.y + 8.0f * k),
                         32.0f * k, 11.0f * k, GOLD);
    }

    for (const Tower& t : m_towers) t.Draw(map, assets);
}