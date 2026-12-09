#include "MapAssets.hpp"
#include "AssetFinder.hpp"
#include "Fonts.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace {
    
    const std::array<const char*, MapCount> kTowerFolders    = {"Forrest Towers", "Desert Towers", "Devil Towers"};
    const std::array<const char*, MapCount> kParticleFolders = {"Forest", "Desert", "Devils"};

   
    const std::array<const char*, TowerLineCount> kBulletNames = {"CannonAmmo", "Arrow", "MagicOrb"};

    std::string Lower(const std::string& s) {
        std::string out;
        for (char c : s) out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        return out;
    }

   
    std::string ResolveDir(const std::string& parent, const std::string& sub) {
        const std::string dir = parent + "/" + sub;
        if (DirectoryExists(dir.c_str())) return dir;
        TraceLog(LOG_WARNING, "Folder not found: %s", dir.c_str());
        return parent;
    }

    void ApplyCrispFilter(TextureHandle& handle) {
        
        if (handle.IsLoaded() && handle.Get().height <= 160)
            SetTextureFilter(handle.Get(), TEXTURE_FILTER_POINT);
    }

    TextureHandle Load(const std::string& dir, const char* name) {
        if (name[0] == '\0') return TextureHandle{};  
        const std::string path = FindAsset(dir, name, ".png;.jpg;.jpeg");
        if (path.empty()) return TextureHandle{};      
        TextureHandle handle(path);
        ApplyCrispFilter(handle);
        return handle;
    }

    TextureHandle LoadTrimmed(const std::string& path) {
        Image img = LoadImage(path.c_str());
        if (img.data == nullptr) {
            TraceLog(LOG_WARNING, "Could not read image: %s", path.c_str());
            return TextureHandle{};
        }
        ImageAlphaCrop(&img, 0.1f);                    
        const Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);                              
        if (tex.id == 0) return TextureHandle{};
        TextureHandle handle(tex);
        ApplyCrispFilter(handle);
        return handle;
    }

    TextureHandle LoadEnemy(const std::string& dir, const char* name) {
        if (name[0] == '\0') return TextureHandle{};
        const std::string path = FindAsset(dir, name, ".png;.jpg;.jpeg");
        if (path.empty()) return TextureHandle{};
        return LoadTrimmed(path);
    }

    
    std::vector<std::string> ListImages(const std::string& dir) {
        std::vector<std::string> out;
        if (!DirectoryExists(dir.c_str())) return out;
        FilePathList files = LoadDirectoryFilesEx(dir.c_str(), ".png;.jpg;.jpeg", false);
        for (unsigned int i = 0; i < files.count; ++i) out.emplace_back(files.paths[i]);
        UnloadDirectoryFiles(files);
        std::sort(out.begin(), out.end());
        return out;
    }

   
    TextureHandle LoadEnemyFromFolder(const std::string& dir, std::size_t kind) {
        const std::vector<std::string> images = ListImages(dir);
        if (kind >= images.size()) {
            TraceLog(LOG_WARNING, "No enemy image #%d in %s (found %d)",
                     static_cast<int>(kind) + 1, dir.c_str(), static_cast<int>(images.size()));
            return TextureHandle{};
        }
        TraceLog(LOG_INFO, "Enemy kind %d uses file: %s", static_cast<int>(kind), images[kind].c_str());
        return LoadTrimmed(images[kind]);
    }
}

MapAssets::MapAssets() {
    const std::array<std::pair<const char*, const char*>, 6> bossAssets = {{
        {"Desert Boss", "scorpion_tyrant"},
        {"Desert Boss", "sun_pharaoh"},
        {"Forrest Boss", "elder_treant"},
        {"Forrest Boss", "ironfang_warlord"},
        {"Hell Boss", "cerberus"},
        {"Hell Boss", "infernal_overlord"}
    }};
    for (std::size_t i = 0; i < bossAssets.size(); ++i) {
        const std::string dir = std::string("assets/textures/boss/") + bossAssets[i].first;
        m_bosses[i] = Load(dir, bossAssets[i].second);
    }

    for (int m = 0; m < MapCount; ++m) {
        const MapType type = static_cast<MapType>(m);
        const MapConfig& cfg = GetMapConfig(type);
        const auto mi = static_cast<std::size_t>(m);

        const std::string enemyDir = ResolveDir("assets/textures/enemies", Lower(ToString(type)));
        for (std::size_t k = 0; k < 3; ++k) {
            m_enemies[mi][k] = (cfg.enemyNames[k][0] == '\0')
                ? LoadEnemyFromFolder(enemyDir, k)
                : LoadEnemy(enemyDir, cfg.enemyNames[k]);
        }

        const std::string towerDir = ResolveDir("assets/textures/towers", kTowerFolders[mi]);
        for (std::size_t line = 0; line < TowerLineCount; ++line)
            for (std::size_t level = 0; level < TowerLevelCount; ++level)
                m_towers[mi][line][level] = Load(towerDir, cfg.towerNames[line][level]);

        // Bullets: only from this map's own folder, never from another map's
        const std::string particleDir = std::string("assets/textures/particles/") + kParticleFolders[mi];
        if (DirectoryExists(particleDir.c_str())) {
            for (std::size_t line = 0; line < TowerLineCount; ++line)
                m_bullets[mi][line] = Load(particleDir, kBulletNames[line]);
        } else {
            TraceLog(LOG_WARNING, "Folder not found: %s", particleDir.c_str());
        }
    }

    m_explosion = Load("assets/textures", "explosion");
}

const Texture2D* MapAssets::Enemy(MapType map, int kind) const {
    if (kind < 0 || kind > 2) return nullptr;
    const TextureHandle& h = m_enemies[static_cast<std::size_t>(map)][static_cast<std::size_t>(kind)];
    return h.IsLoaded() ? &h.Get() : nullptr;
}

const Texture2D* MapAssets::Boss(BossType type) const {
    const int index = static_cast<int>(type) - 1;
    if (index < 0 || static_cast<std::size_t>(index) >= m_bosses.size()) return nullptr;
    const TextureHandle& h = m_bosses[static_cast<std::size_t>(index)];
    return h.IsLoaded() ? &h.Get() : nullptr;
}

const Texture2D* MapAssets::Tower(MapType map, int line, int level) const {
    if (line < 0 || line >= TowerLineCount || level < 0 || level >= TowerLevelCount) return nullptr;
    const TextureHandle& h = m_towers[static_cast<std::size_t>(map)]
                                     [static_cast<std::size_t>(line)]
                                     [static_cast<std::size_t>(level)];
    return h.IsLoaded() ? &h.Get() : nullptr;
}

const Texture2D* MapAssets::Bullet(MapType map, int line) const {
    if (line < 0 || line >= TowerLineCount) return nullptr;
    const TextureHandle& h = m_bullets[static_cast<std::size_t>(map)][static_cast<std::size_t>(line)];
    return h.IsLoaded() ? &h.Get() : nullptr;
}

const Texture2D* MapAssets::Explosion() const {
    return m_explosion.IsLoaded() ? &m_explosion.Get() : nullptr;
}

void DrawSpriteBottom(const Texture2D& tex, Vector2 anchor, float height, Color tint) {
    const float w = height * static_cast<float>(tex.width) / static_cast<float>(tex.height);
    const Rectangle src{0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};
    const Rectangle dest{anchor.x - w / 2.0f, anchor.y - height, w, height};
    DrawTexturePro(tex, src, dest, Vector2{0.0f, 0.0f}, 0.0f, tint);
}

void DrawMissingSprite(Vector2 anchor, float height) {
    const float w = height * 0.8f;
    const Rectangle r{anchor.x - w / 2.0f, anchor.y - height, w, height};
    DrawRectangleRec(r, Color{120, 0, 120, 170});
    DrawRectangleLinesEx(r, 3.0f, Color{255, 80, 255, 255});
    const int size = static_cast<int>(height * 0.6f);
    Ui::Text("?", static_cast<int>(anchor.x) - Ui::Width("?", size) / 2,
             static_cast<int>(anchor.y - height / 2.0f) - size / 2, size, RAYWHITE);
}