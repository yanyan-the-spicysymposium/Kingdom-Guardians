#include "Fonts.hpp"

namespace {
    const Font* g_active = nullptr;   

    Font Current() { return g_active ? *g_active : GetFontDefault(); }
    float Spacing(int size) { return static_cast<float>(size) * 0.04f; }
}

UiFont::UiFont(const std::string& path) {
    if (!FileExists(path.c_str())) {
        TraceLog(LOG_WARNING, "Font not found: %s (using default font)", path.c_str());
        return;
    }
    m_font = LoadFontEx(path.c_str(), 96, nullptr, 0);
    if (m_font.texture.id != 0) {
        SetTextureFilter(m_font.texture, TEXTURE_FILTER_BILINEAR);
        m_loaded = true;
        g_active = &m_font;
    }
}

UiFont::~UiFont() {
    if (m_loaded) {
        g_active = nullptr;
        UnloadFont(m_font);
    }
}

void Ui::Text(const char* text, int x, int y, int size, Color color) {
    DrawTextEx(Current(), text, Vector2{static_cast<float>(x), static_cast<float>(y)},
               static_cast<float>(size), Spacing(size), color);
}

int Ui::Width(const char* text, int size) {
    return static_cast<int>(
        MeasureTextEx(Current(), text, static_cast<float>(size), Spacing(size)).x);
}