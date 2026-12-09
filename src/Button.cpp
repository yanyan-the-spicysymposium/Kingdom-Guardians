#include "Button.hpp"
#include "AudioManager.hpp"
#include "Fonts.hpp"
#include <utility>

Button::Button(Rectangle bounds, std::string label)
    : m_bounds(bounds), m_label(std::move(label)) {}

void Button::Update() {
    if (!m_enabled) {
        m_hovered = m_pressed = m_clicked = false;
        return;
    }
    const Vector2 mouse = GetMousePosition();
    m_hovered = CheckCollisionPointRec(mouse, m_bounds);
    m_pressed = m_hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    // A click is the mouse being released while still over the button
    m_clicked = m_hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    if (m_clicked) Audio::Play(Sfx::CLICK);
}

void Button::Draw() const {
    // Royal blue like the castle roofs
    Color fill = Color{34, 72, 156, 255};
    if (m_hovered) fill = Color{60, 110, 210, 255};
    if (m_pressed) fill = Color{22, 50, 112, 255};
    if (!m_enabled) fill = Color{78, 84, 98, 255};

    DrawRectangleRec(m_bounds, fill);
    // Soft highlight on the top half
    DrawRectangleRec(Rectangle{m_bounds.x, m_bounds.y, m_bounds.width, m_bounds.height * 0.45f},
                     Fade(WHITE, m_enabled ? 0.10f : 0.04f));

    // Gold frame like the banner emblems
    const Color gold{255, 215, 0, 255};
    Color border = m_selected ? gold : Color{200, 160, 40, 255};
    if (m_hovered) border = Color{255, 235, 120, 255};
    if (!m_enabled) border = Color{120, 120, 125, 255};
    DrawRectangleLinesEx(m_bounds, m_selected ? 5.0f : 3.0f, border);

    const int fontSize = 34;
    const int textW = Ui::Width(m_label.c_str(), fontSize);
    const int tx = static_cast<int>(m_bounds.x + (m_bounds.width - static_cast<float>(textW)) / 2.0f);
    const int ty = static_cast<int>(m_bounds.y + (m_bounds.height - static_cast<float>(fontSize)) / 2.0f);
    const Color textColor = m_enabled ? RAYWHITE : Color{140, 145, 155, 255};
    Ui::Text(m_label.c_str(), tx + 2, ty + 2, fontSize, Color{8, 14, 40, 200});   // navy shadow
    Ui::Text(m_label.c_str(), tx, ty, fontSize, textColor);
}