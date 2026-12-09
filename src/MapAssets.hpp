#pragma once
#include "GameConfig.hpp"
#include "GameState.hpp"
#include "TextureHandle.hpp"
#include <array>
#include <raylib.h>

class MapAssets {
public:
    MapAssets();

    const Texture2D* Enemy(MapType map, int kind) const;                // kind 0..2
    const Texture2D* Boss(BossType type) const;
    const Texture2D* Tower(MapType map, int line, int level) const;     // both 0-based
    const Texture2D* Bullet(MapType map, int line) const;               // line 0..2
    const Texture2D* Explosion() const;                                 // shared by all maps

private:
    std::array<std::array<TextureHandle, 3>, MapCount> m_enemies;
    std::array<TextureHandle, 6> m_bosses;
    std::array<std::array<std::array<TextureHandle, TowerLevelCount>, TowerLineCount>, MapCount> m_towers;
    std::array<std::array<TextureHandle, TowerLineCount>, MapCount> m_bullets;
    TextureHandle m_explosion;
};

// Draws a texture 'height' pixels tall (aspect ratio kept), bottom-center at 'anchor'.
void DrawSpriteBottom(const Texture2D& tex, Vector2 anchor, float height, Color tint = WHITE);

// Purple "?" box shown when a texture is missing, so it is never hidden.
void DrawMissingSprite(Vector2 anchor, float height);