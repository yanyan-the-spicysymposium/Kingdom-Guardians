#pragma once
#include <raylib.h>
#include <string>

class Button {
public:
    Button(Rectangle bounds, std::string label);

    void Update();                       // call once per frame
    void Draw() const;                   // draw only, never changes state
    bool IsClicked() const { return m_clicked; }
    void SetEnabled(bool enabled) { m_enabled = enabled; }
    void SetSelected(bool selected) { m_selected = selected; }
    void SetLabel(const std::string& label) { m_label = label; }

private:
    Rectangle   m_bounds;
    std::string m_label;
    bool m_hovered  = false;
    bool m_pressed  = false;
    bool m_clicked  = false;
    bool m_enabled  = true;
    bool m_selected = false;
};