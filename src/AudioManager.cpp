#include "AudioManager.hpp"
#include "AssetFinder.hpp"
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <vector>

namespace {
    const AudioManager* g_instance = nullptr;

    constexpr float kMusicVolume = 0.45f;
    constexpr float kSfxVolume   = 0.7f;
    constexpr int   kRate        = 44100;

    const std::array<const char*, 4> kTrackNames = {"Menu BG", "Forest BG", "Desert BG", "Devil BG"};

    // One synthesized note: pitch slides f0 -> f1. shape: 0 sine, 1 square, 2 noise.
    struct Note { float f0, f1, dur, vol; int shape; };

    std::vector<short> Synth(std::initializer_list<Note> notes) {
        std::vector<short> out;
        unsigned seed = 12345u;
        for (const Note& n : notes) {
            const int count = static_cast<int>(n.dur * static_cast<float>(kRate));
            float phase = 0.0f;
            for (int i = 0; i < count; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(count);
                const float f = n.f0 + (n.f1 - n.f0) * t;
                phase += f / static_cast<float>(kRate);
                if (phase >= 1.0f) phase -= 1.0f;

                float s = 0.0f;
                if (n.shape == 0)      s = std::sin(6.2831853f * phase);
                else if (n.shape == 1) s = (phase < 0.5f ? 0.6f : -0.6f);
                else {
                    seed = seed * 1664525u + 1013904223u;
                    s = static_cast<float>((seed >> 8) & 0xFFFFu) / 32768.0f - 1.0f;
                }

                const float env = (1.0f - t) * (1.0f - t);                      // fade out
                const float attack = std::fmin(1.0f, static_cast<float>(i) / (0.004f * kRate));
                float v = s * n.vol * env * attack;
                if (v > 1.0f) v = 1.0f;
                if (v < -1.0f) v = -1.0f;
                out.push_back(static_cast<short>(v * 32767.0f));
            }
        }
        return out;
    }

    Sound MakeSound(const std::vector<short>& samples) {
        Wave w{};
        w.frameCount = static_cast<unsigned int>(samples.size());
        w.sampleRate = kRate;
        w.sampleSize = 16;
        w.channels = 1;
        w.data = const_cast<short*>(samples.data());
        Sound s = LoadSoundFromWave(w);   // copies the data, so the vector can go away
        SetSoundVolume(s, kSfxVolume);
        return s;
    }
}

AudioManager::AudioManager() {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        TraceLog(LOG_WARNING, "Audio device not available: the game will be silent");
        return;
    }

    
    for (int i = 0; i < kTrackCount; ++i) {
        const std::string path = FindAsset("assets/audio/music", kTrackNames[static_cast<std::size_t>(i)],
                                           ".mp3;.ogg;.wav");
        if (path.empty()) continue;   // FindAsset already logged it
        Music m = LoadMusicStream(path.c_str());
        if (m.stream.buffer == nullptr) {
            TraceLog(LOG_WARNING, "Could not load music: %s", path.c_str());
            continue;
        }
        m.looping = true;             // the 3-minute track repeats forever
        SetMusicVolume(m, kMusicVolume);
        m_music[static_cast<std::size_t>(i)] = m;
    }

    // Generated sound effects
    const auto set = [this](Sfx id, const std::vector<short>& data) {
        m_sounds[static_cast<std::size_t>(id)] = MakeSound(data);
    };
    set(Sfx::CLICK,       Synth({{900, 600, 0.05f, 0.4f, 0}}));
    set(Sfx::PLACE,       Synth({{200, 120, 0.12f, 0.6f, 1}, {400, 800, 0.10f, 0.4f, 0}}));
    set(Sfx::SHOOT,       Synth({{500, 200, 0.08f, 0.22f, 2}, {700, 300, 0.06f, 0.18f, 0}}));
    set(Sfx::HIT,         Synth({{150, 60, 0.12f, 0.45f, 2}}));
    set(Sfx::DEFEAT,      Synth({{988, 988, 0.06f, 0.4f, 0}, {1319, 1319, 0.18f, 0.4f, 0}}));
    set(Sfx::UPGRADE,     Synth({{523, 523, 0.08f, 0.5f, 0}, {659, 659, 0.08f, 0.5f, 0},
                                 {784, 784, 0.08f, 0.5f, 0}, {1047, 1047, 0.22f, 0.5f, 0}}));
    set(Sfx::WAVE_START,  Synth({{196, 196, 0.15f, 0.5f, 1}, {294, 294, 0.30f, 0.5f, 1}}));
    set(Sfx::WAVE_CLEAR,  Synth({{523, 523, 0.10f, 0.5f, 0}, {659, 659, 0.10f, 0.5f, 0},
                                 {784, 784, 0.28f, 0.5f, 0}}));
    set(Sfx::BOSS,        Synth({{80, 50, 0.50f, 0.7f, 1}, {0, 0, 0.05f, 0.0f, 0}, {70, 40, 0.60f, 0.7f, 1}}));
    set(Sfx::KINGDOM_HIT, Synth({{120, 50, 0.25f, 0.7f, 2}, {90, 40, 0.20f, 0.6f, 1}}));
    set(Sfx::GAME_OVER,   Synth({{440, 330, 0.30f, 0.5f, 0}, {330, 247, 0.30f, 0.5f, 0},
                                 {247, 165, 0.60f, 0.5f, 0}}));
    set(Sfx::VICTORY,     Synth({{523, 523, 0.12f, 0.5f, 0}, {659, 659, 0.12f, 0.5f, 0},
                                 {784, 784, 0.12f, 0.5f, 0}, {1047, 1047, 0.50f, 0.5f, 0}}));
    set(Sfx::ERROR_BUZZ,  Synth({{160, 160, 0.15f, 0.4f, 1}}));

    g_instance = this;
}

AudioManager::~AudioManager() {
    g_instance = nullptr;
    if (!IsAudioDeviceReady()) return;

    for (Music& m : m_music) {
        if (m.stream.buffer != nullptr) { StopMusicStream(m); UnloadMusicStream(m); }
    }
    for (Sound& s : m_sounds) {
        if (s.stream.buffer != nullptr) UnloadSound(s);
    }
    CloseAudioDevice();   // after everything above is unloaded
}

void AudioManager::Update() {
    if (m_current == Track::NONE || m_paused) return;
    Music& m = m_music[static_cast<std::size_t>(m_current)];
    if (m.stream.buffer != nullptr) UpdateMusicStream(m);
}

void AudioManager::SetTrack(Track track) {
    if (track == m_current) return;   // already the right track: never restart it

    // Only one track may play at a time
    if (m_current != Track::NONE) {
        Music& old = m_music[static_cast<std::size_t>(m_current)];
        if (old.stream.buffer != nullptr) StopMusicStream(old);
    }
    m_current = track;
    m_paused = false;

    if (track != Track::NONE) {
        Music& next = m_music[static_cast<std::size_t>(track)];
        if (next.stream.buffer != nullptr) PlayMusicStream(next);
    }
}

void AudioManager::SetPaused(bool paused) {
    if (paused == m_paused) return;
    m_paused = paused;
    if (m_current == Track::NONE) return;
    Music& m = m_music[static_cast<std::size_t>(m_current)];
    if (m.stream.buffer == nullptr) return;
    if (paused) PauseMusicStream(m);
    else        ResumeMusicStream(m);
}

void AudioManager::ToggleMute() {
    m_muted = !m_muted;
    SetMasterVolume(m_muted ? 0.0f : 1.0f);
}

void AudioManager::Play(Sfx sfx) const {
    const Sound& s = m_sounds[static_cast<std::size_t>(sfx)];
    if (s.stream.buffer != nullptr) PlaySound(s);
}

void Audio::Play(Sfx sfx) {
    if (g_instance) g_instance->Play(sfx);
}