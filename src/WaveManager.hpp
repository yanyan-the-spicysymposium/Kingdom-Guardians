#pragma once
#include "GameConfig.hpp"
#include <cstddef>
#include <vector>

// One enemy the wave wants to spawn
struct SpawnRequest {
    int   kind;          // 0 easy, 1 difficult, 2 boss
    int   entrance;      // which route (0-based)
    float healthScale;   // later waves are tougher
    BossType bossType = BossType::NONE;
};

// Runs the 20 waves. It only DECIDES what spawns and when; Game creates the enemies.
// A wave starts only when the player asks for it.
class WaveManager {
public:
    void Reset(MapType map, int entranceCount);

    bool CanStartWave() const { return m_phase == Phase::WAITING && m_wave < 20; }
    void StartNextWave();
    void Update(float dt, std::vector<SpawnRequest>& out);   // frame-rate independent timer
    void FinishWave();

    bool IsRunning() const { return m_phase == Phase::RUNNING; }
    bool AllSpawned() const { return m_next >= m_queue.size(); }
    bool IsFinalWaveDone() const { return m_wave == 20 && m_phase == Phase::WAITING; }

    int         CurrentWave() const { return m_wave; }   // 0 before the first wave starts
    std::size_t SpawnedCount() const { return m_next; }
    std::size_t TotalCount() const { return m_queue.size(); }

private:
    enum class Phase { WAITING, RUNNING };

    Phase                     m_phase = Phase::WAITING;
    int                       m_wave = 0;
    MapType                   m_map = MapType::FOREST;
    int                       m_entrances = 1;
    std::vector<SpawnRequest> m_queue;
    std::size_t               m_next = 0;
    float                     m_timer = 0.0f;
    float                     m_interval = 1.0f;
};