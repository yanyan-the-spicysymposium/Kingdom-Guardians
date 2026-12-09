#pragma once
#include "Button.hpp"
#include "GameState.hpp"
#include "TextInput.hpp"
#include "TextureHandle.hpp"
#include <array>
#include <string>
#include <vector>

// What the menu tells Game to do after each Update()
enum class MenuAction { NONE, START_GAME, QUIT };

// Handles every menu screen: main, how to play, developers, credits,
// player registration and map selection. Game owns the GameState; the menu
// receives it by reference and changes it when the player navigates.
class MainMenu {
public:
    MainMenu();

    MenuAction Update(GameState& state);
    void Draw(GameState state) const;

    MapType GetSelectedMap() const { return m_selectedMap; }
    const std::string& GetUsername() const { return m_nameInput.GetText(); }

private:
    void DrawBackground(GameState state) const;
    void DrawMainScreen() const;
    void DrawHowToPlay() const;
    void DrawDevelopers() const;
    void DrawCredits() const;
    void DrawRegistration() const;
    void DrawMapSelection() const;

    MapType m_selectedMap = MapType::FOREST;
    int     m_page = 0;                 // How to Play page

    // Declared in this order so the constructor's initializer list matches
    TextureHandle m_background;         // the intro picture (loaded once)
    Button    m_startButton;
    Button    m_howToButton;
    Button    m_developersButton;
    Button    m_creditsButton;
    Button    m_exitButton;
    Button    m_backButton;
    Button    m_prevButton;
    Button    m_nextButton;
    Button    m_continueButton;
    TextInput m_nameInput;
    std::vector<Button> m_mapButtons;   // the three map cards
    std::array<TextureHandle, MapCount> m_previews;   // small map pictures for the cards
};