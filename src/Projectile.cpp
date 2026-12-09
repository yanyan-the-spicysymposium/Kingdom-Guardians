#include "Projectile.hpp"
#include <algorithm>
#include <cmath>
#include <raymath.h>

namespace {
    constexpr float kBulletRadius   = 5.0f;    // map pixels
    constexpr float kExplosionTime  = 0.45f;   // seconds for the whole animation
    constexpr float kArrowWidth     = 30.0f;   // drawn size in map pixels
    constexpr float kRoundWidth     = 16.0f;
}

// ---------------- Projectile ----------------

Projectile::Projectile(Vector2 start, int targetId, Vector2 targetPos, int line,
                       float speed, float damage, float splashRadius)
    : m_pos(start), m_targetPos(targetPos), m_targetId(targetId), m_line(line),
      m_speed(speed), m_damage(damage), m_splash(splashRadius) {
    const Vector2 d = Vector2Subtract(targetPos, start);
    m_angleDeg = std::atan2(d.y, d.x) * RAD2DEG;
}

void Projectile::Update(float dt, const std::vector<Enemy>& enemies) {
    m_age += dt;

    // Follow the target while it is alive; otherwise fly to where it was last seen
    float targetRadius = 10.0f;
    for (const Enemy& e : enemies) {
        if (e.GetId() == m_targetId && !e.IsDead()) {
            m_targetPos = e.GetCenter();
            targetRadius = e.GetRadius();
            break;
        }
    }

    const Vector2 toTarget = Vector2Subtract(m_targetPos, m_pos);
    const float dist = Vector2Length(toTarget);
    const float step = m_speed * dt;   // frame-rate independent

    if (dist <= step || dist < 0.001f) {   // would reach or pass the target this frame
        m_pos = m_targetPos;
        m_arrived = true;
        return;
    }

    const Vector2 dir = Vector2Scale(toTarget, 1.0f / dist);
    m_pos = Vector2Add(m_pos, Vector2Scale(dir, step));
    m_angleDeg = std::atan2(dir.y, dir.x) * RAD2DEG;

    if (CheckCollisionCircles(m_pos, kBulletRadius, m_targetPos, targetRadius))
        m_arrived = true;
}

void Projectile::Draw(const GameMap& map, const Texture2D* tex) const {
    const Vector2 s = map.ToScreen(m_pos);
    const float k = map.GetScale();

    if (!tex) {   // asset missing: purple box (the Debug Console names the file)
        DrawMissingSprite(Vector2{s.x, s.y + 7.0f * k}, 14.0f * k);
        return;
    }

    const float w = (m_line == 1 ? kArrowWidth : kRoundWidth) * k;
    const float h = w * static_cast<float>(tex->height) / static_cast<float>(tex->width);

    float rotation = 0.0f;                              // cannonballs stay as they are
    if (m_line == 1)      rotation = m_angleDeg;        // arrows point where they fly (art faces right)
    else if (m_line == 2) rotation = m_age * 240.0f;    // magic orbs spin

    const Rectangle src{0.0f, 0.0f, static_cast<float>(tex->width), static_cast<float>(tex->height)};
    const Rectangle dest{s.x, s.y, w, h};
    DrawTexturePro(*tex, src, dest, Vector2{w / 2.0f, h / 2.0f}, rotation, WHITE);
}

// ---------------- Explosion ----------------

Explosion::Explosion(Vector2 position, float size) : m_pos(position), m_size(size) {}

bool Explosion::IsDone() const {
    return m_age >= kExplosionTime;
}

void Explosion::Draw(const GameMap& map, const Texture2D* tex) const {
    const Vector2 s = map.ToScreen(m_pos);
    const float k = map.GetScale();
    const float progress = std::clamp(m_age / kExplosionTime, 0.0f, 1.0f);
    const float size = m_size * k;

    if (!tex) {   // asset missing: simple expanding circle
        DrawCircleV(s, size * 0.5f * progress, Fade(ORANGE, 1.0f - progress));
        return;
    }

    // Frames are square and laid out in one row: frame count = width / height
    const int frames = std::max(1, static_cast<int>(std::lround(
        static_cast<double>(tex->width) / static_cast<double>(tex->height))));
    const int frame = std::min(frames - 1, static_cast<int>(progress * static_cast<float>(frames)));
    const float frameW = static_cast<float>(tex->width) / static_cast<float>(frames);

    const Rectangle src{frameW * static_cast<float>(frame), 0.0f, frameW, static_cast<float>(tex->height)};
    const Rectangle dest{s.x - size / 2.0f, s.y - size / 2.0f, size, size};
    DrawTexturePro(*tex, src, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}

// ---------------- ProjectileManager ----------------

void ProjectileManager::Clear() {
    m_projectiles.clear();
    m_explosions.clear();
    m_fired = 0;
    m_impacts = 0;
}

void ProjectileManager::Fire(Vector2 start, const Enemy& target, int line,
                             float speed, float damage, float splashRadius) {
    m_projectiles.emplace_back(start, target.GetId(), target.GetCenter(), line,
                               speed, damage, splashRadius);
    ++m_fired;
}

void ProjectileManager::Impact(const Projectile& p, std::vector<Enemy>& enemies) {
    if (p.GetSplashRadius() > 0.0f) {
        // Splash: everything inside the blast takes the damage once
        for (Enemy& e : enemies) {
            if (!e.IsDead() &&
                CheckCollisionCircles(p.GetPosition(), p.GetSplashRadius(), e.GetCenter(), e.GetRadius()))
                e.TakeDamage(p.GetDamage());
        }
    } else {
        // Single target: only the enemy it was fired at, and only if it is still alive
        for (Enemy& e : enemies) {
            if (e.GetId() == p.GetTargetId()) {
                if (!e.IsDead()) e.TakeDamage(p.GetDamage());
                break;
            }
        }
    }

    const float size = p.GetSplashRadius() > 0.0f ? p.GetSplashRadius() * 2.2f : 26.0f;
    m_explosions.emplace_back(p.GetPosition(), size);
    ++m_impacts;
}

void ProjectileManager::Update(float dt, std::vector<Enemy>& enemies) {
    for (Projectile& p : m_projectiles) p.Update(dt, enemies);

    // Apply impacts first, erase afterwards: never erase inside the loop
    for (const Projectile& p : m_projectiles)
        if (p.HasArrived()) Impact(p, enemies);

    m_projectiles.erase(
        std::remove_if(m_projectiles.begin(), m_projectiles.end(),
                       [](const Projectile& p) { return p.HasArrived(); }),
        m_projectiles.end());

    for (Explosion& e : m_explosions) e.Update(dt);
    m_explosions.erase(
        std::remove_if(m_explosions.begin(), m_explosions.end(),
                       [](const Explosion& e) { return e.IsDone(); }),
        m_explosions.end());
}

void ProjectileManager::Draw(const GameMap& map, const MapAssets& assets, MapType mapType) const {
    for (const Projectile& p : m_projectiles)
        p.Draw(map, assets.Bullet(mapType, p.GetLine()));
    for (const Explosion& e : m_explosions)
        e.Draw(map, assets.Explosion());
}