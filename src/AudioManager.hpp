#pragma once
#include <array>
#include <raylib.h>

enum class Sfx {
    CLICK, PLACE, SHOOT, HIT, DEFEAT, UPGRADE, WAVE_START, WAVE_CLEAR,
    BOSS, KINGDOM_HIT, GAME_OVER, VICTORY, ERROR_BUZZ, COUNT
};

// Same order as the maps: Track = 1 + MapType
enum class Track { MENU, FOREST, DESERT, DEVIL, NONE };


class AudioManager {
public:
    AudioManager();
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    void Update();                    // feeds the music stream, call every frame
    void SetTrack(Track track);       // stops the old track, starts the new one
    void SetPaused(bool paused);
    void ToggleMute();
    void Play(Sfx sfx) const;

private:
    static constexpr int kTrackCount = 4;
    std::array<Music, kTrackCount>                         m_music{};
    std::array<Sound, static_cast<int>(Sfx::COUNT)>        m_sounds{};
    Track m_current = Track::NONE;
    bool  m_paused = false;
    bool  m_muted = false;
};


namespace Audio {
    void Play(Sfx sfx);
}