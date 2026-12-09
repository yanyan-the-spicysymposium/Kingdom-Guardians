#include "Enemy.hpp"
#include "GameConfig.hpp"
#include "MapAssets.hpp"
#include <algorithm>
#include <raymath.h>

namespace {
    constexpr float kHitFlashTime = 0.15f;

  
    float SpriteHeight(int kind) { return kind == 2 ? 60.0f : (kind == 1 ? 36.0f : 24.0f); }

    // Very wide pictures (like a snake) are not allowed to be wider than this many heights
    constexpr float kMaxAspect = 1.5f;

    float BarWidth(int kind)  { return kind == 2 ? 64.0f : (kind == 1 ? 40.0f : 28.0f); }
    float BarHeight(int kind) { return kind == 2 ? 9.0f  : (kind == 1 ? 6.0f  : 5.0f); }
}

Enemy::Enemy(const WaypointPath* path, int kind, int id, float healthScale, BossType bossType)
    : m_path(path),
      m_pos(path->empty() ? Vector2{0.0f, 0.0f} : path->front()),
      m_kind(kind),
      m_id(id),
      m_bossType(bossType) {
    const EnemyStats& st = GetEnemyStats(kind);
    m_maxHealth = st.health * healthScale;
    m_health    = m_maxHealth;
    m_speed     = st.speed;
    m_radius    = st.radius;
    m_reward    = st.reward;
    m_damage    = st.damage;
    if (m_bossType != BossType::NONE) {
        const BossStats& boss = GetBossStats(m_bossType);
        m_maxHealth = boss.health * healthScale;
        m_health = m_maxHealth;
        m_speed = boss.speed;
        m_radius = boss.radius;
        m_reward = boss.reward;
        m_damage = boss.damage;
        m_defense = boss.defense;
        m_spriteHeight = boss.spriteHeight;
    }
    if (path->size() < 2) m_reachedEnd = true;   // nothing to walk
}

Vector2 Enemy::GetCenter() const {
    const float lift = m_bossType == BossType::NONE ? 12.0f : m_spriteHeight * 0.52f;
    return Vector2{m_pos.x, m_pos.y - lift};
}

void Enemy::TakeDamage(float amount) {
    if (IsDead()) return;
    m_health -= amount * (1.0f - m_defense);
    m_hitFlash = kHitFlashTime;
}

void Enemy::ApplySlow(float duration, float speedMultiplier) {
    m_slowTimer = std::max(m_slowTimer, duration);
    m_slowMultiplier = std::min(m_slowMultiplier, speedMultiplier);
}

void Enemy::ApplyStun(float duration) {
    m_stunTimer = std::max(m_stunTimer, duration);
}

void Enemy::PushBack(float distance) {
    if (m_reachedEnd || m_path->size() < 2) return;

    m_travelled = std::max(0.0f, m_travelled - distance);
    float remaining = m_travelled;
    m_pos = m_path->front();
    m_target = 1;

    for (std::size_t i = 1; i < m_path->size(); ++i) {
        const Vector2 start = (*m_path)[i - 1];
        const Vector2 end = (*m_path)[i];
        const Vector2 segment = Vector2Subtract(end, start);
        const float length = Vector2Length(segment);
        if (remaining < length) {
            m_pos = Vector2Add(start, Vector2Scale(segment, remaining / length));
            m_target = i;
            m_facingLeft = segment.x < 0.0f;
            return;
        }
        remaining -= length;
        m_pos = end;
        m_target = i + 1;
    }

    m_target = m_path->size() - 1;
}

void Enemy::Update(float dt) {
    if (m_hitFlash > 0.0f) m_hitFlash -= dt;
    m_animationTime += dt;
    if (m_reachedEnd) return;

    if (m_stunTimer > 0.0f) {
        m_stunTimer = std::max(0.0f, m_stunTimer - dt);
        return;
    }
    if (m_slowTimer > 0.0f) {
        m_slowTimer = std::max(0.0f, m_slowTimer - dt);
        if (m_slowTimer <= 0.0f) m_slowMultiplier = 1.0f;
    }

    float remaining = m_speed * m_slowMultiplier * dt;   // distance we may travel this frame

    // A long frame can cross several waypoints, so loop until the distance is used up.
    while (remaining > 0.0f && !m_reachedEnd) {
        const Vector2 target = (*m_path)[m_target];
        const Vector2 toTarget = Vector2Subtract(target, m_pos);
        const float dist = Vector2Length(toTarget);

        if (dist <= remaining) {
            if (std::abs(toTarget.x) > 0.001f) m_facingLeft = toTarget.x < 0.0f;
            m_pos = target;
            remaining -= dist;
            m_travelled += dist;
            ++m_target;
            if (m_target >= m_path->size()) m_reachedEnd = true;
        } else {
            if (std::abs(toTarget.x) > 0.001f) m_facingLeft = toTarget.x < 0.0f;
            m_pos = Vector2Add(m_pos, Vector2Scale(toTarget, remaining / dist));
            m_travelled += remaining;
            remaining = 0.0f;
        }
    }
}

void Enemy::Draw(const GameMap& map, const Texture2D* tex) const {
    const Vector2 s = map.ToScreen(m_pos);
    const float k = map.GetScale();

    float height = (m_bossType == BossType::NONE ? SpriteHeight(m_kind) : m_spriteHeight) * k;
    if (tex && m_bossType == BossType::NONE) {
        // Keep very wide sprites from becoming huge
        const float aspect = static_cast<float>(tex->width) / static_cast<float>(tex->height);
        if (aspect > kMaxAspect) height *= kMaxAspect / aspect;
    }

    DrawEllipse(static_cast<int>(s.x), static_cast<int>(s.y + 8.0f * k),
                height * 0.35f, height * 0.12f, Color{0, 0, 0, 90});

    // Turns red for a moment after taking damage
    const float flash = std::clamp(m_hitFlash / kHitFlashTime, 0.0f, 1.0f);
    const auto g = static_cast<unsigned char>(255.0f - 150.0f * flash);
    const Color tint{255, g, g, 255};

    const Vector2 anchor{s.x, s.y + 10.0f * k};   // the feet
    if (tex && m_bossType != BossType::NONE) {
        const BossStats& boss = GetBossStats(m_bossType);
        const int frames = std::max(1, boss.animationFrames);
        const float frameWidth = static_cast<float>(tex->width) / static_cast<float>(frames);
        const int frame = static_cast<int>(m_animationTime * boss.animationSpeed) % frames;
        const float sourceX = static_cast<float>(frame) * frameWidth;
        const Rectangle src{m_facingLeft ? sourceX + frameWidth : sourceX, 0.0f,
                            m_facingLeft ? -frameWidth : frameWidth, static_cast<float>(tex->height)};
        const float width = height * frameWidth / static_cast<float>(tex->height);
        const Rectangle dest{anchor.x - width / 2.0f, anchor.y - height, width, height};
        DrawTexturePro(*tex, src, dest, Vector2{0.0f, 0.0f}, 0.0f, tint);
    } else if (tex) DrawSpriteBottom(*tex, anchor, height, tint);
    else     DrawMissingSprite(anchor, height);

    // Health bar right above the head
    const float barW = (m_bossType == BossType::NONE ? BarWidth(m_kind)
                                                      : std::max(90.0f, m_spriteHeight * 0.85f)) * k;
    const float barH = BarHeight(m_kind) * k;
    const float bx = s.x - barW / 2.0f;
    const float by = anchor.y - height - barH - 3.0f * k;
    const float ratio = std::clamp(m_health / m_maxHealth, 0.0f, 1.0f);
    const Color fill = ratio > 0.5f ? Color{90, 220, 90, 255}
                     : ratio > 0.25f ? Color{240, 170, 40, 255}
                                     : Color{235, 70, 70, 255};
    DrawRectangleRec(Rectangle{bx - 1.0f, by - 1.0f, barW + 2.0f, barH + 2.0f}, Color{0, 0, 0, 200});
    DrawRectangleRec(Rectangle{bx, by, barW * ratio, barH}, fill);
    if (m_kind == 2)
        DrawRectangleLinesEx(Rectangle{bx - 1.0f, by - 1.0f, barW + 2.0f, barH + 2.0f}, 1.5f, GOLD);
}