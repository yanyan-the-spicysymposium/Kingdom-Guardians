#pragma once
#include <cstddef>
#include <raylib.h>
#include <string>


class TextInput {
public:
    explicit TextInput(std::size_t maxLength);

    void Update();                   // reads typed characters and Backspace
    void Draw(Rectangle box) const;

    const std::string& GetText() const { return m_text; }
    bool IsEmpty() const { return m_text.empty(); }

private:
    std::string m_text;
    std::size_t m_maxLength;
};