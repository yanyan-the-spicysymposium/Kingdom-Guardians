#pragma once
#include "Enemy.hpp"
#include "GameMap.hpp"
#include "GameState.hpp"
#include "MapAssets.hpp"
#include <raylib.h>
#include <vector>

// A bullet flying toward an enemy. It remembers the enemy's ID (not a pointer),
// so it can never point at an enemy that was removed.
class Projectile {
public:
    Projectile(Vector2 start, int targetId, Vector2 targetPos, int line,
               float speed, float damage, float splashRadius);

    void Update(float dt, const std::vector<Enemy>& enemies);
    void Draw(const GameMap& map, const Texture2D* tex) const;

    bool    HasArrived() const { return m_arrived; }
    Vector2 GetPosition() const { return m_pos; }
    int     GetTargetId() const { return m_targetId; }
    int     GetLine() const { return m_line; }
    float   GetDamage() const { return m_damage; }
    float   GetSplashRadius() const { return m_splash; }

private:
    Vector2 m_pos;
    Vector2 m_targetPos;        // last known position of the target
    int     m_targetId;
    int     m_line;
    float   m_speed;
    float   m_damage;
    float   m_splash;
    float   m_angleDeg = 0.0f;
    float   m_age = 0.0f;
    bool    m_arrived = false;
};

// One explosion animation (a row of square frames in explosion.png).
class Explosion {
public:
    Explosion(Vector2 position, float size);

    void Update(float dt) { m_age += dt; }
    bool IsDone() const;
    void Draw(const GameMap& map, const Texture2D* tex) const;

private:
    Vector2 m_pos;
    float   m_size;     // map pixels
    float   m_age = 0.0f;
};

// Owns all bullets and explosions, applies the damage, and keeps them safe to remove.
class ProjectileManager {
public:
    void Clear();
    void Fire(Vector2 start, const Enemy& target, int line,
              float speed, float damage, float splashRadius);
    void Update(float dt, std::vector<Enemy>& enemies);
    void Draw(const GameMap& map, const MapAssets& assets, MapType mapType) const;

    // For sound effects: how many shots / impacts happened since the last call
    int TakeFiredCount()  { const int n = m_fired;   m_fired = 0;   return n; }
    int TakeImpactCount() { const int n = m_impacts; m_impacts = 0; return n; }

private:
    void Impact(const Projectile& p, std::vector<Enemy>& enemies);

    std::vector<Projectile> m_projectiles;
    std::vector<Explosion>  m_explosions;
    int m_fired = 0;
    int m_impacts = 0;
};