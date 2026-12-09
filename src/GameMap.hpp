#pragma once
#include "GameState.hpp"
#include "TextureHandle.hpp"
#include <raylib.h>

class GameMap {
public:
    explicit GameMap(MapType type);

    void Draw() const;
    bool IsLoaded() const { return m_texture.IsLoaded(); }

    Vector2 ToScreen(Vector2 mapPos) const;
    Vector2 ToMap(Vector2 screenPos) const;

    MapType GetType() const { return m_type; }
    float   GetScale() const { return m_scale; }

private:
    MapType       m_type;
    TextureHandle m_texture;
    Rectangle     m_dest{};        // where the image sits on screen
    float         m_scale = 1.0f;  // screen pixels per map pixel
};