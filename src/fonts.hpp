#pragma once
#include <raylib.h>
#include <string>

class UiFont {
public:
    explicit UiFont(const std::string& path);
    ~UiFont();

    UiFont(const UiFont&) = delete;
    UiFont& operator=(const UiFont&) = delete;
    UiFont(UiFont&&) = delete;
    UiFont& operator=(UiFont&&) = delete;

private:
    Font m_font{};
    bool m_loaded = false;
};

namespace Ui {
    void Text(const char* text, int x, int y, int size, Color color);
    int  Width(const char* text, int size);
}