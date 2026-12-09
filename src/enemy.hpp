#pragma once
#include "GameConfig.hpp"
#include "GameMap.hpp"
#include "Path.hpp"
#include <cstddef>
#include <raylib.h>

// One enemy walking along a route. Stats come from GameConfig.
class Enemy {
public:
    // 'path' points at static route data that outlives every Enemy.
    // 'id' is unique per enemy: bullets remember the id, never a pointer.
    // 'healthScale' lets waves make later enemies tougher.
    Enemy(const WaypointPath* path, int kind, int id, float healthScale = 1.0f,
          BossType bossType = BossType::NONE);

    void Update(float dt);                                      // speed * dt, frame-rate independent
    void Draw(const GameMap& map, const Texture2D* tex) const;  // tex may be nullptr (missing asset)
    void TakeDamage(float amount);
    void ApplySlow(float duration, float speedMultiplier);
    void ApplyStun(float duration);
    void PushBack(float distance);

    bool    IsDead() const { return m_health <= 0.0f; }
    bool    HasReachedEnd() const { return m_reachedEnd; }
    int     GetId() const { return m_id; }
    int     GetKind() const { return m_kind; }                  // 0 easy, 1 difficult, 2 boss
    int     GetReward() const { return m_reward; }
    int     GetDamage() const { return m_damage; }
    float   GetRadius() const { return m_radius; }
    float   GetProgress() const { return m_travelled; }         // distance walked along the path
    Vector2 GetPosition() const { return m_pos; }                // feet position on the path
    Vector2 GetCenter() const;
    BossType GetBossType() const { return m_bossType; }
    float   GetHealth() const { return m_health; }
    float   GetMaxHealth() const { return m_maxHealth; }

private:
    const WaypointPath* m_path;
    Vector2             m_pos;
    int                 m_kind;
    int                 m_id;
    BossType            m_bossType = BossType::NONE;
    float               m_maxHealth = 1.0f;
    float               m_health = 1.0f;
    float               m_speed = 0.0f;          // map pixels per second
    float               m_slowTimer = 0.0f;
    float               m_slowMultiplier = 1.0f;
    float               m_stunTimer = 0.0f;
    float               m_radius = 10.0f;
    float               m_defense = 0.0f;
    float               m_travelled = 0.0f;
    float               m_hitFlash = 0.0f;       // > 0 while flashing red after a hit
    float               m_animationTime = 0.0f;
    float               m_spriteHeight = 0.0f;
    int                 m_reward = 0;
    int                 m_damage = 0;
    std::size_t         m_target = 1;            // waypoint we are walking toward
    bool                m_reachedEnd = false;
    bool                m_facingLeft = false;
};