#include "TextureHandle.hpp"

TextureHandle::TextureHandle(const std::string& path) {
    if (FileExists(path.c_str())) {
        m_texture = LoadTexture(path.c_str());
        if (IsLoaded()) SetTextureFilter(m_texture, TEXTURE_FILTER_BILINEAR);
    } else {
        TraceLog(LOG_WARNING, "Missing asset: %s", path.c_str());
    }
}

TextureHandle::TextureHandle(Texture2D adopted) : m_texture(adopted) {}

TextureHandle::~TextureHandle() {
    Release();
}

TextureHandle::TextureHandle(TextureHandle&& other) noexcept
    : m_texture(other.m_texture) {
    other.m_texture = Texture2D{};
}

TextureHandle& TextureHandle::operator=(TextureHandle&& other) noexcept {
    if (this != &other) {
        Release();
        m_texture = other.m_texture;
        other.m_texture = Texture2D{};
    }
    return *this;
}

void TextureHandle::Release() {
    if (IsLoaded()) {
        UnloadTexture(m_texture);
        m_texture = Texture2D{};
    }
}