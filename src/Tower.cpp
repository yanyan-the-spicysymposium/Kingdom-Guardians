#include "Tower.hpp"
#include <algorithm>
#include <cstddef>
#include <raymath.h>

namespace {
    constexpr float kTowerHeight = 56.0f;   // map pixels
    constexpr float kRecoilTime  = 0.12f;
    constexpr float kGlowTime    = 0.7f;
    constexpr float kMuzzleLift  = 30.0f;   // bullets leave from the top of the tower
}

Tower::Tower(MapType map, int line, Vector2 position)
    : m_map(map), m_line(line), m_pos(position) {}

const char* Tower::GetName() const {
    return GetMapConfig(m_map).towerNames[static_cast<std::size_t>(m_line)]
                                         [static_cast<std::size_t>(m_levelIndex)];
}

const TowerStats& Tower::GetStats() const {
    return GetTowerStats(m_line, m_levelIndex);
}

float Tower::GetRange() const {
    return GetStats().range;
}

int Tower::GetUpgradeCost() const {
    if (!CanUpgrade()) return 0;
    return GetMapConfig(m_map).upgradeCost[static_cast<std::size_t>(m_levelIndex)];
}

const char* Tower::GetNextName() const {
    if (!CanUpgrade()) return "";
    return GetMapConfig(m_map).towerNames[static_cast<std::size_t>(m_line)]
                                         [static_cast<std::size_t>(m_levelIndex + 1)];
}

const TowerStats* Tower::GetNextStats() const {
    if (!CanUpgrade()) return nullptr;
    return &GetTowerStats(m_line, m_levelIndex + 1);
}

void Tower::Upgrade() {
    if (!CanUpgrade()) return;   // never beyond Level 3
    ++m_levelIndex;              // new texture, name and stats follow from the level
    m_glow = kGlowTime;
}

// The enemy that has walked the furthest (closest to the castle) inside the range
const Enemy* Tower::FindTarget(const std::vector<Enemy>& enemies) const {
    const float range = GetRange();
    const Enemy* best = nullptr;
    for (const Enemy& e : enemies) {
        if (e.IsDead() || e.HasReachedEnd()) continue;
        if (Vector2Distance(m_pos, e.GetPosition()) > range + e.GetRadius()) continue;
        if (!best || e.GetProgress() > best->GetProgress()) best = &e;
    }
    return best;
}

void Tower::Update(float dt, const std::vector<Enemy>& enemies, ProjectileManager& projectiles) {
    if (m_cooldown > 0.0f) m_cooldown -= dt;
    if (m_recoil   > 0.0f) m_recoil   -= dt;
    if (m_glow     > 0.0f) m_glow     -= dt;
    if (m_cooldown > 0.0f) return;

    const Enemy* target = FindTarget(enemies);
    if (!target) return;

    const TowerStats& st = GetStats();
    projectiles.Fire(Vector2{m_pos.x, m_pos.y - kMuzzleLift}, *target, m_line,
                     st.projectileSpeed, st.damage, st.splashRadius);
    m_cooldown = st.fireInterval;
    m_recoil = kRecoilTime;
}

void Tower::Draw(const GameMap& map, const MapAssets& assets) const {
    const Vector2 s = map.ToScreen(m_pos);
    const float k = map.GetScale();

    // Grows slightly right after a shot
    const float kick = m_recoil > 0.0f ? 1.0f + 0.10f * (m_recoil / kRecoilTime) : 1.0f;
    const float height = kTowerHeight * k * kick;

    DrawEllipse(static_cast<int>(s.x), static_cast<int>(s.y + 8.0f * k),
                28.0f * k, 9.0f * k, Color{0, 0, 0, 90});

    // Golden glow after an upgrade
    if (m_glow > 0.0f) {
        const float a = std::clamp(m_glow / kGlowTime, 0.0f, 1.0f);
        DrawEllipse(static_cast<int>(s.x), static_cast<int>(s.y + 8.0f * k),
                    (34.0f + 16.0f * (1.0f - a)) * k, (12.0f + 6.0f * (1.0f - a)) * k,
                    Fade(GOLD, 0.55f * a));
    }

    const Vector2 anchor{s.x, s.y + 14.0f * k};
    const Texture2D* tex = assets.Tower(m_map, m_line, m_levelIndex);
    if (tex) DrawSpriteBottom(*tex, anchor, height);
    else     DrawMissingSprite(anchor, height);
}

void Tower::DrawRange(const GameMap& map) const {
    const Vector2 s = map.ToScreen(m_pos);
    const float r = GetRange() * map.GetScale();
    DrawCircleV(s, r, Fade(WHITE, 0.08f));
    DrawCircleLines(static_cast<int>(s.x), static_cast<int>(s.y), r, Fade(WHITE, 0.6f));
}