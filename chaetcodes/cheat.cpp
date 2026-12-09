#include "cheat.hpp"
#include "../src/Constants.hpp"
#include "../src/Enemy.hpp"
#include "../src/GameMap.hpp"
#include "../src/TowerManager.hpp"
#include <algorithm>
#include <array>

namespace
{
    constexpr float kAreaRadius = 24.0f;
    constexpr float kPathTolerance = 32.0f;
    constexpr float kFireDuration = 10.0f;
    constexpr float kFireDamagePerSecond = 24.0f;
    constexpr float kIceDuration = 8.0f;
    constexpr float kSlowMultiplier = 0.5f;
    constexpr float kStunDuration = 5.0f;
    constexpr float kShortEffectDuration = 1.2f;
    constexpr float kWaterPushDistance = 96.0f;
    constexpr int kAnimationFrames = 4;
    constexpr float kAnimationFramesPerSecond = 8.0f;

    Vector2 Subtract(Vector2 a, Vector2 b)
    {
        return Vector2{a.x - b.x, a.y - b.y};
    }

    Vector2 Add(Vector2 a, Vector2 b)
    {
        return Vector2{a.x + b.x, a.y + b.y};
    }

    Vector2 Scale(Vector2 value, float scale)
    {
        return Vector2{value.x * scale, value.y * scale};
    }

    float LengthSquared(Vector2 value)
    {
        return value.x * value.x + value.y * value.y;
    }

    float DotProduct(Vector2 a, Vector2 b)
    {
        return a.x * b.x + a.y * b.y;
    }

    float DistanceSquaredToSegment(Vector2 point, Vector2 start, Vector2 end)
    {
        const Vector2 segment = Subtract(end, start);
        const float lengthSquared = LengthSquared(segment);
        if (lengthSquared <= 0.0f)
            return LengthSquared(Subtract(point, start));

        const Vector2 fromStart = Subtract(point, start);
        const float t = std::clamp(DotProduct(fromStart, segment) / lengthSquared, 0.0f, 1.0f);
        const Vector2 nearest = Add(start, Scale(segment, t));
        return LengthSquared(Subtract(point, nearest));
    }

    float FieldDuration(ElementalType type)
    {
        switch (type)
        {
        case ElementalType::FIRE:
            return kFireDuration;
        case ElementalType::ICE:
            return kIceDuration;
        case ElementalType::WATER:
        case ElementalType::EARTH:
            return kShortEffectDuration;
        }
        return kShortEffectDuration;
    }

    const TextureHandle &FieldTexture(ElementalType type,
                                      const TextureHandle &fire,
                                      const TextureHandle &ice,
                                      const TextureHandle &water,
                                      const TextureHandle &earth)
    {
        switch (type)
        {
        case ElementalType::FIRE:
            return fire;
        case ElementalType::ICE:
            return ice;
        case ElementalType::WATER:
            return water;
        case ElementalType::EARTH:
            return earth;
        }
        return fire;
    }

    Color FieldColor(ElementalType type)
    {
        switch (type)
        {
        case ElementalType::FIRE:
            return Color{255, 80, 20, 255};
        case ElementalType::ICE:
            return Color{90, 190, 255, 255};
        case ElementalType::WATER:
            return Color{50, 140, 255, 255};
        case ElementalType::EARTH:
            return Color{190, 140, 70, 255};
        }
        return WHITE;
    }
}

CheatSystem::CheatSystem() = default;

void CheatSystem::Reset()
{
    m_fields.clear();
    m_hasSelection = false;
    m_arrowSequenceProgress = 0;
    m_unlocked = false;
}

void CheatSystem::SelectElement(ElementalType type)
{
    if (m_hasSelection && m_selected == type)
    {
        m_hasSelection = false;
        return;
    }
    m_selected = type;
    m_hasSelection = true;
}

void CheatSystem::CancelSelection()
{
    m_hasSelection = false;
}

bool CheatSystem::RegisterArrowKey(int key)
{
    if (m_unlocked)
        return false;

    static constexpr std::array<int, 8> sequence = {
        KEY_UP, KEY_UP, KEY_DOWN, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_LEFT, KEY_RIGHT
    };

    if (key == sequence[static_cast<std::size_t>(m_arrowSequenceProgress)])
    {
        ++m_arrowSequenceProgress;
        if (m_arrowSequenceProgress == static_cast<int>(sequence.size()))
        {
            m_arrowSequenceProgress = 0;
            m_unlocked = true;
            return true;
        }
    }
    else
    {
        m_arrowSequenceProgress = key == sequence[0] ? 1 : 0;
    }
    return false;
}

void CheatSystem::MaximizePlacedTowers(TowerManager &towers) const
{
    towers.MaximizePlacedTowers();
}

bool CheatSystem::IsNearPath(Vector2 position, const std::vector<WaypointPath> &paths) const
{
    const float toleranceSquared = kPathTolerance * kPathTolerance;
    for (const WaypointPath &path : paths)
    {
        for (std::size_t i = 1; i < path.size(); ++i)
        {
            if (DistanceSquaredToSegment(position, path[i - 1], path[i]) <= toleranceSquared)
                return true;
        }
    }
    return false;
}

ElementalPlacement CheatSystem::PlaceSelected(Vector2 position,
    const std::vector<WaypointPath> &paths,
    std::vector<Enemy> &enemies)
{
    if (!m_hasSelection)
        return ElementalPlacement::NONE;
    if (!IsNearPath(position, paths))
        return ElementalPlacement::INVALID;

    const float radiusSquared = kAreaRadius * kAreaRadius;
    if (m_selected == ElementalType::WATER || m_selected == ElementalType::EARTH)
    {
        for (Enemy &enemy : enemies)
        {
            if (enemy.IsDead() || enemy.HasReachedEnd() ||
                LengthSquared(Subtract(enemy.GetPosition(), position)) > radiusSquared)
                continue;
            if (m_selected == ElementalType::WATER)
                enemy.PushBack(kWaterPushDistance);
            else
                enemy.ApplyStun(kStunDuration);
        }
    }

    m_fields.push_back(Field{m_selected, position, 0.0f, FieldDuration(m_selected)});
    m_hasSelection = false;
    return ElementalPlacement::PLACED;
}

void CheatSystem::Update(float dt, std::vector<Enemy> &enemies)
{
    for (Field &field : m_fields)
    {
        const float activeTime = std::min(dt, field.lifetime - field.age);
        if (activeTime > 0.0f &&
            (field.type == ElementalType::FIRE || field.type == ElementalType::ICE))
        {
            const float radiusSquared = kAreaRadius * kAreaRadius;
            for (Enemy &enemy : enemies)
            {
                if (enemy.IsDead() || enemy.HasReachedEnd() ||
                    LengthSquared(Subtract(enemy.GetPosition(), field.position)) > radiusSquared)
                    continue;
                if (field.type == ElementalType::FIRE)
                    enemy.TakeDamage(kFireDamagePerSecond * activeTime);
                else
                    enemy.ApplySlow(activeTime + 0.1f, kSlowMultiplier);
            }
        }
        field.age = std::min(field.age + dt, field.lifetime);
    }

    m_fields.erase(std::remove_if(m_fields.begin(), m_fields.end(),
    [](const Field &field)
    { return field.age >= field.lifetime; }),
    m_fields.end());
}

void CheatSystem::Draw(const GameMap &map) const
{
    for (const Field &field : m_fields)
    {
        const TextureHandle &handle = FieldTexture(field.type, m_fire, m_ice, m_water, m_earth);
        if (!handle.IsLoaded())
            continue;

        const Texture2D &texture = handle.Get();
        const int frame = static_cast<int>(field.age * kAnimationFramesPerSecond) % kAnimationFrames;
        const float frameWidth = static_cast<float>(texture.width) / kAnimationFrames;
        const Rectangle source{frameWidth * frame, 0.0f, frameWidth, static_cast<float>(texture.height)};
        const float scale = map.GetScale();
        const float width = kAreaRadius * 2.0f * scale;
        const float height = width * static_cast<float>(texture.height) / frameWidth;
        const Vector2 center = map.ToScreen(field.position);
        const float remaining = field.lifetime - field.age;
        const float fade = std::clamp(std::min(field.age / 0.15f, remaining / 0.2f), 0.0f, 1.0f);
        const Color color = FieldColor(field.type);
        DrawCircleV(center, kAreaRadius * scale, Fade(color, 0.12f * fade));
        DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y),
        kAreaRadius * scale, Fade(color, 0.65f * fade));
        const Rectangle destination{center.x - width / 2.0f, center.y - height / 2.0f, width, height};
        DrawTexturePro(texture, source, destination, Vector2{0.0f, 0.0f}, 0.0f, Fade(WHITE, fade));
    }
}

void CheatSystem::DrawTargeting(const GameMap &map, Vector2 screenPosition) const
{
    if (!m_hasSelection)
        return;
    const Vector2 position = map.ToMap(screenPosition);
    const Vector2 center = map.ToScreen(position);
    const float radius = kAreaRadius * map.GetScale();
    const Color color = FieldColor(m_selected);
    DrawCircleV(center, radius, Fade(color, 0.15f));
    DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), radius, color);
}

const char *CheatSystem::SelectedElementName() const
{
    if (!m_hasSelection)
        return "";
    switch (m_selected)
    {
    case ElementalType::FIRE:
        return "Fire";
    case ElementalType::ICE:
        return "Ice";
    case ElementalType::WATER:
        return "Water";
    case ElementalType::EARTH:
        return "Earth";
    }
    return "";
}