#pragma once
#include <raylib.h>
#include <string>

// RAII wrapper around a Raylib Texture2D. Loads in the constructor,
// unloads in the destructor. Move-only so two objects never unload
// the same texture.
class TextureHandle {
public:
    TextureHandle() = default;
    explicit TextureHandle(const std::string& path);
    explicit TextureHandle(Texture2D adopted);   // takes ownership of an already loaded texture
    ~TextureHandle();

    TextureHandle(const TextureHandle&) = delete;
    TextureHandle& operator=(const TextureHandle&) = delete;
    TextureHandle(TextureHandle&& other) noexcept;
    TextureHandle& operator=(TextureHandle&& other) noexcept;

    bool IsLoaded() const { return m_texture.id != 0; }
    const Texture2D& Get() const { return m_texture; }

private:
    void Release();

    Texture2D m_texture{};   // id == 0 means "nothing loaded"
};