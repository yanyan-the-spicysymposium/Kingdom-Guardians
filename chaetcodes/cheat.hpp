#ifndef CHEAT_H
#define CHEAT_H

#include "../src/Path.hpp"
#include "../src/TextureHandle.hpp"
#include <raylib.h>
#include <vector>

class Enemy;
class GameMap;
class TowerManager;

enum class ElementalType {
    FIRE,
    ICE,
    WATER,
    EARTH
};

enum class ElementalPlacement {
    NONE,
    INVALID,
    PLACED
};

class CheatSystem {
public:
    CheatSystem();

    void Reset();
    void SelectElement(ElementalType type);
    void CancelSelection();
    bool RegisterArrowKey(int key);
    bool HasSelectedElement() const { return m_hasSelection; }
    bool IsUnlocked() const { return m_unlocked; }

    void MaximizePlacedTowers(TowerManager& towers) const;
    ElementalPlacement PlaceSelected(Vector2 position,
                                     const std::vector<WaypointPath>& paths,
                                     std::vector<Enemy>& enemies);
    void Update(float dt, std::vector<Enemy>& enemies);

    void Draw(const GameMap& map) const;
    void DrawTargeting(const GameMap& map, Vector2 screenPosition) const;
    const char* SelectedElementName() const;

private:
    struct Field {
        ElementalType type;
        Vector2 position;
        float age;
        float lifetime;
    };

    bool IsNearPath(Vector2 position, const std::vector<WaypointPath>& paths) const;

    TextureHandle m_fire{"assets/cheats/fire_sheet.png"};
    TextureHandle m_ice{"assets/cheats/ice_sheet.png"};
    TextureHandle m_water{"assets/cheats/water_wave_sheet.png"};
    TextureHandle m_earth{"assets/cheats/earth_spike_sheet.png"};
    std::vector<Field> m_fields;
    ElementalType m_selected = ElementalType::FIRE;
    bool m_hasSelection = false;
    int m_arrowSequenceProgress = 0;
    bool m_unlocked = false;
};

#endif // CHEAT_H