#include "TextInput.hpp"
#include "Fonts.hpp"
#include <cmath>

TextInput::TextInput(std::size_t maxLength) : m_maxLength(maxLength) {}

void TextInput::Update() {
    // GetCharPressed returns every character typed this frame, then 0
    int c = GetCharPressed();
    while (c > 0) {
        const bool printable = (c >= 32 && c <= 125);
        const bool leadingSpace = (c == 32 && m_text.empty());
        if (printable && !leadingSpace && m_text.size() < m_maxLength)
            m_text.push_back(static_cast<char>(c));
        c = GetCharPressed();
    }
    // Pressed OR held-down repeat, so holding Backspace keeps deleting
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !m_text.empty())
        m_text.pop_back();
}

void TextInput::Draw(Rectangle box) const {
    DrawRectangleRec(box, Color{12, 22, 52, 255});
    DrawRectangleLinesEx(box, 4.0f, Color{255, 215, 0, 255});

    const int size = 48;
    const int tx = static_cast<int>(box.x) + 24;
    const int ty = static_cast<int>(box.y + (box.height - static_cast<float>(size)) / 2.0f);

    if (m_text.empty()) {
        Ui::Text("Type your name...", tx, ty, size, Color{130, 145, 185, 255});
    } else {
        Ui::Text(m_text.c_str(), tx, ty, size, RAYWHITE);
    }

    // Blinking cursor
    if (std::fmod(GetTime(), 1.0) < 0.5) {
        const int cx = tx + (m_text.empty() ? 0 : Ui::Width(m_text.c_str(), size)) + 4;
        DrawRectangle(cx, ty + 4, 3, size - 4, RAYWHITE);
    }
}