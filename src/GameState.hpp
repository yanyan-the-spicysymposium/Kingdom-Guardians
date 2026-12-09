#pragma once


enum class GameState {
    MAIN_MENU,
    HOW_TO_PLAY,
    DEVELOPERS,
    CREDITS,
    PLAYER_REGISTRATION,
    MAP_SELECTION,
    PLAYING,
    PAUSED,
    GAME_OVER,
    VICTORY
};

enum class MapType { FOREST, DESERT, DEVIL };

constexpr int MapCount = 3;

inline const char* ToString(MapType map) {
    switch (map) {
        case MapType::FOREST: return "Forest";
        case MapType::DESERT: return "Desert";
        case MapType::DEVIL:  return "Devil";
    }
    return "Unknown";
}