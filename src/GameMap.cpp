#include "GameMap.hpp"
#include "AssetFinder.hpp"
#include "Constants.hpp"
#include "Fonts.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

namespace {
    
    const std::array<const char*, MapCount> kMapNames = {"Forest", "Desert", "Devil"};

    std::string FindMapFile(MapType type) {
        return FindAsset("assets/textures", kMapNames[static_cast<std::size_t>(type)], ".png;.jpg;.jpeg");
    }
}

GameMap::GameMap(MapType type)
    : m_type(type),
      m_texture(FindMapFile(type)) {
    if (m_texture.IsLoaded()) SetTextureFilter(m_texture.Get(), TEXTURE_FILTER_POINT);

    const float screenW = static_cast<float>(Config::ScreenWidth);
    const float screenH = static_cast<float>(Config::ScreenHeight);

   
    m_scale = std::min(screenW / Config::MapWidth, screenH / Config::MapHeight);

    const float w = Config::MapWidth  * m_scale;
    const float h = Config::MapHeight * m_scale;
    m_dest = Rectangle{(screenW - w) / 2.0f, (screenH - h) / 2.0f, w, h};
}

Vector2 GameMap::ToScreen(Vector2 mapPos) const {
    return Vector2{m_dest.x + mapPos.x * m_scale, m_dest.y + mapPos.y * m_scale};
}

Vector2 GameMap::ToMap(Vector2 screenPos) const {
    return Vector2{(screenPos.x - m_dest.x) / m_scale, (screenPos.y - m_dest.y) / m_scale};
}

void GameMap::Draw() const {
    DrawRectangle(0, 0, Config::ScreenWidth, Config::ScreenHeight, Color{15, 20, 15, 255});

    if (m_texture.IsLoaded()) {
        const Texture2D& tex = m_texture.Get();
        const Rectangle src{0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};
        DrawTexturePro(tex, src, m_dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
        return;
    }

    DrawRectangleRec(m_dest, Color{40, 30, 35, 255});
    const std::string line1 = std::string(ToString(m_type)) + " map is not available yet";
    const std::string line2 = std::string("Expected an image named '") +
                              kMapNames[static_cast<std::size_t>(m_type)] + "' in assets/textures";
    const int cx = Config::ScreenWidth / 2;
    Ui::Text(line1.c_str(), cx - Ui::Width(line1.c_str(), 56) / 2, 440, 56, GOLD);
    Ui::Text(line2.c_str(), cx - Ui::Width(line2.c_str(), 32) / 2, 530, 32, RAYWHITE);
    const char* esc = "Press ESC to go back";
    Ui::Text(esc, cx - Ui::Width(esc, 32) / 2, 590, 32, LIGHTGRAY);
}