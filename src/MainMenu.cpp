#include "MainMenu.hpp"
#include "AssetFinder.hpp"
#include "Constants.hpp"
#include "Fonts.hpp"
#include "GameConfig.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

namespace {
    constexpr float kW = static_cast<float>(Config::ScreenWidth);
    constexpr float kH = static_cast<float>(Config::ScreenHeight);

    constexpr float kBtnW = 420.0f;
    constexpr float kBtnH = 76.0f;

   
    constexpr float kMainBtnH   = 60.0f;
    constexpr float kMainBtnY   = 700.0f;
    constexpr float kMainBtnGap = 72.0f;

   
    constexpr float kSmallW = 260.0f;
    constexpr float kSmallH = 64.0f;
    constexpr float kCornerMargin = 40.0f;

    constexpr int   kPreviewW = 452;
    constexpr int   kPreviewH = 254;
    constexpr float kCardW = 480.0f;
    constexpr float kCardH = 282.0f;
    constexpr float kCardGap = 80.0f;
    constexpr float kCardY = 430.0f;


    constexpr float kTitleW = 1240.0f;
    constexpr float kTitleH = 250.0f;
    constexpr float kTitleY = 80.0f;

   
    constexpr const char* kBackgroundName = "Kingdom Guardians";
    constexpr bool kDrawTitleText = true;

    
    const std::array<const char*, MapCount> kMapNames = {"Forest", "Desert", "Devil"};

    
    const Color kGold      = Color{255, 215, 0, 255};     // banner emblems
    const Color kDarkGold  = Color{200, 160, 40, 255};
    const Color kPanelFill = Color{16, 30, 70, 238};      // deep royal blue
    const Color kCardFill  = Color{34, 68, 140, 255};     // castle-roof blue
    const Color kShadow    = Color{8, 14, 40, 210};       // navy text shadow
    const Color kSoftText  = Color{170, 195, 245, 255};   // light blue for small hints

    

    struct Member { const char* role; const char* name; };
    const std::array<Member, 7> kDevelopers = {{
        {"Manager", "David Jeremiah Paulo"},
        {"Artist and Assistant Developer", "Arvin Anunuevo"},
        {"Tester", "Kailen Dingle"},
        {"Audio",  "Jasmine Puebla"},
        {"Tester", "April Lutao"},
        {"Artist",  "Jasper Orogan"},
        {"Lead Developer", "Marianne B. Oledan"}
    }};

    const std::array<const char*, 6> kCredits = {
        "Game built with raylib - raylib.com",
        "Font: Cinzel by Natanael Gama",
        "Map, enemy and tower artwork: Created by Arvin Anunuevo",
        "Developed by Marianne B. Oledan",
        "Music: Credits to rightful owners",
        "Made with C++ and the C++ Standard Library"
    };

    struct Page { const char* title; const char* line1; const char* line2; const char* line3; };
    const std::array<Page, 8> kPages = {{
        {"The Objective",
         "Defend your kingdom from 20 waves of enemies.",
         "Enemies march along a path toward your castle.",
         "Stop them before they reach it!"},
        {"Placing Towers",
         "Click a + marker on the map to open the shop.",
         "Choose a tower and pay its price in coins.",
         "Towers can only be built on + markers."},
        {"Upgrading Towers",
         "Click a placed tower to see its information.",
         "Pay coins to upgrade it up to Level 3.",
         "Each level has a new look and is stronger."},
        {"Coins",
         "You start each map with some coins.",
         "Defeating enemies earns more: 10, 20 or 50.",
         "Spend them wisely on towers and upgrades."},
        {"Enemies",
         "Easy enemies are weak and appear early.",
         "Difficult enemies are tougher and hit harder.",
         "Bosses are huge and arrive on special waves."},
        {"Waves",
         "There are exactly 20 waves.",
         "Press Start Wave when you are ready.",
         "The next wave never starts on its own."},
        {"Kingdom Health",
         "An enemy that reaches the castle damages it.",
         "Health carries over from wave to wave.",
         "Watch the health bar at the top."},
        {"Winning and Losing",
         "Win by defeating the final boss on Wave 20.",
         "Lose if the kingdom's health reaches zero.",
         "Good luck, defender!"}
    }};

    
    const std::array<Color, MapCount> kPreviewColors = {
        Color{60, 130, 60, 255},     // forest
        Color{210, 170, 90, 255},    // desert
        Color{140, 30, 30, 255}      // devil
    };

    // ---------- Helpers ----------

 
    TextureHandle LoadBackground() {
        const std::string path = FindAsset("assets/textures", kBackgroundName, ".png;.jpg;.jpeg");
        if (path.empty()) return TextureHandle{};
        return TextureHandle(path);
    }

    // Loads a map picture shrunk to the card size, so the menu uses very little memory.
    TextureHandle LoadPreview(int mapIndex) {
        const std::string path = FindAsset("assets/textures", kMapNames[static_cast<std::size_t>(mapIndex)],
                                           ".png;.jpg;.jpeg");
        if (path.empty()) return TextureHandle{};

        Image img = LoadImage(path.c_str());
        if (img.data == nullptr) {
            TraceLog(LOG_WARNING, "Could not read image: %s", path.c_str());
            return TextureHandle{};
        }
        ImageResize(&img, kPreviewW, kPreviewH);
        const Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);                       // the CPU copy is no longer needed
        if (tex.id == 0) return TextureHandle{};
        return TextureHandle(tex);
    }

    Rectangle CardRect(int i) {
        const float total  = static_cast<float>(MapCount) * kCardW + static_cast<float>(MapCount - 1) * kCardGap;
        const float startX = (kW - total) / 2.0f;
        return Rectangle{startX + static_cast<float>(i) * (kCardW + kCardGap), kCardY, kCardW, kCardH};
    }

    // Text with a drop shadow, centered on centerX
    void TextCenteredAt(const char* text, int centerX, int y, int size, Color color) {
        const int x = centerX - Ui::Width(text, size) / 2;
        Ui::Text(text, x + 3, y + 3, size, kShadow);
        Ui::Text(text, x, y, size, color);
    }

    void TextCentered(const char* text, int y, int size, Color color) {
        TextCenteredAt(text, Config::ScreenWidth / 2, y, size, color);
    }

    // Blue panel with a double gold border
    void DrawPanel(Rectangle r) {
        DrawRectangleRec(r, kPanelFill);
        DrawRectangleLinesEx(r, 4.0f, kGold);
        DrawRectangleLinesEx(Rectangle{r.x + 10, r.y + 10, r.width - 20, r.height - 20}, 2.0f, kDarkGold);
    }

    // Gold line with a diamond in the middle
    void DrawDivider(int centerX, int y, int halfWidth) {
        DrawRectangle(centerX - halfWidth, y - 1, halfWidth - 20, 3, kGold);
        DrawRectangle(centerX + 20, y - 1, halfWidth - 20, 3, kGold);
        DrawPoly(Vector2{static_cast<float>(centerX), static_cast<float>(y)}, 4, 11.0f, 0.0f, kGold);
    }

    void DrawTowerShape(int x, int groundY, int height) {
        const Color stone{60, 60, 80, 255};
        DrawRectangle(x, groundY - height, 50, height, stone);
        for (int i = 0; i < 3; ++i)   // battlements
            DrawRectangle(x + i * 20, groundY - height - 12, 10, 12, stone);
        DrawRectangle(x + 18, groundY - 40, 14, 40, Color{20, 20, 30, 255});   // door
    }

    Button MakeButton(float centerX, float y, float w, const char* label, float h = kBtnH) {
        return Button(Rectangle{centerX - w / 2.0f, y, w, h}, label);
    }
}

MainMenu::MainMenu()
    : m_background(LoadBackground()),
      m_startButton(MakeButton(kW / 2.0f, kMainBtnY, kBtnW, "Start Game", kMainBtnH)),
      m_howToButton(MakeButton(kW / 2.0f, kMainBtnY + kMainBtnGap, kBtnW, "How to Play", kMainBtnH)),
      // Developers: small, bottom-left corner
      m_developersButton(Rectangle{kCornerMargin, kH - kSmallH - 16.0f, kSmallW, kSmallH}, "Developers"),
      // Credits: small, bottom-right corner
      m_creditsButton(Rectangle{kW - kSmallW - kCornerMargin, kH - kSmallH - 16.0f, kSmallW, kSmallH}, "Credits"),
      m_exitButton(MakeButton(kW / 2.0f, kMainBtnY + 2.0f * kMainBtnGap, kBtnW, "Exit Game", kMainBtnH)),
      m_backButton(MakeButton(kW / 2.0f, kH - 130, kBtnW, "Back")),
      m_prevButton(MakeButton(kW / 2.0f - 400.0f, 850, 300.0f, "Previous")),
      m_nextButton(MakeButton(kW / 2.0f + 400.0f, 850, 300.0f, "Next")),
      m_continueButton(MakeButton(kW / 2.0f, 640, kBtnW, "Continue")),
      m_nameInput(12) {
    for (int i = 0; i < MapCount; ++i) {
        m_mapButtons.emplace_back(CardRect(i), "");   // card text is drawn separately
        m_previews[static_cast<std::size_t>(i)] = LoadPreview(i);
    }
}

MenuAction MainMenu::Update(GameState& state) {
    switch (state) {
        case GameState::MAIN_MENU:
            m_startButton.Update();
            m_howToButton.Update();
            m_developersButton.Update();
            m_creditsButton.Update();
            m_exitButton.Update();
            if (m_startButton.IsClicked())            state = GameState::PLAYER_REGISTRATION;
            else if (m_howToButton.IsClicked())     { m_page = 0; state = GameState::HOW_TO_PLAY; }
            else if (m_developersButton.IsClicked())  state = GameState::DEVELOPERS;
            else if (m_creditsButton.IsClicked())     state = GameState::CREDITS;
            else if (m_exitButton.IsClicked())        return MenuAction::QUIT;
            break;

        case GameState::HOW_TO_PLAY: {
            const int last = static_cast<int>(kPages.size()) - 1;
            m_prevButton.SetEnabled(m_page > 0);
            m_nextButton.SetEnabled(m_page < last);
            m_prevButton.Update();
            m_nextButton.Update();
            m_backButton.Update();
            if (m_prevButton.IsClicked() && m_page > 0)    --m_page;
            if (m_nextButton.IsClicked() && m_page < last) ++m_page;
            if (m_backButton.IsClicked() || IsKeyPressed(KEY_ESCAPE)) state = GameState::MAIN_MENU;
            break;
        }

        case GameState::DEVELOPERS:
        case GameState::CREDITS:
            m_backButton.Update();
            if (m_backButton.IsClicked() || IsKeyPressed(KEY_ESCAPE)) state = GameState::MAIN_MENU;
            break;

        case GameState::PLAYER_REGISTRATION:
            m_nameInput.Update();
            m_continueButton.SetEnabled(!m_nameInput.IsEmpty());
            m_continueButton.Update();
            m_backButton.Update();
            if (m_continueButton.IsClicked() ||
                (IsKeyPressed(KEY_ENTER) && !m_nameInput.IsEmpty()))
                state = GameState::MAP_SELECTION;
            else if (m_backButton.IsClicked() || IsKeyPressed(KEY_ESCAPE))
                state = GameState::MAIN_MENU;
            break;

        case GameState::MAP_SELECTION:
            for (Button& b : m_mapButtons) b.Update();
            m_backButton.Update();
            for (std::size_t i = 0; i < m_mapButtons.size(); ++i) {
                if (m_mapButtons[i].IsClicked()) {
                    m_selectedMap = static_cast<MapType>(i);
                    return MenuAction::START_GAME;   
                }
            }
            if (m_backButton.IsClicked() || IsKeyPressed(KEY_ESCAPE))
                state = GameState::PLAYER_REGISTRATION;
            break;

        default:
            break;   
    }
    return MenuAction::NONE;
}

void MainMenu::Draw(GameState state) const {
    DrawBackground(state);
    switch (state) {
        case GameState::MAIN_MENU:           DrawMainScreen();   break;
        case GameState::HOW_TO_PLAY:         DrawHowToPlay();    break;
        case GameState::DEVELOPERS:          DrawDevelopers();   break;
        case GameState::CREDITS:             DrawCredits();      break;
        case GameState::PLAYER_REGISTRATION: DrawRegistration(); break;
        case GameState::MAP_SELECTION:       DrawMapSelection(); break;
        default: break;
    }
}

void MainMenu::DrawBackground(GameState state) const {
    const int W = Config::ScreenWidth;
    const int H = Config::ScreenHeight;

    if (m_background.IsLoaded()) {
       
        const Texture2D& tex = m_background.Get();
        const float scale = std::max(kW / static_cast<float>(tex.width),
                                     kH / static_cast<float>(tex.height));
        const float w = static_cast<float>(tex.width)  * scale;
        const float h = static_cast<float>(tex.height) * scale;
        const Rectangle src{0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};
        const Rectangle dest{(kW - w) / 2.0f, (kH - h) / 2.0f, w, h};
        DrawTexturePro(tex, src, dest, Vector2{0.0f, 0.0f}, 0.0f, WHITE);

        
        if (state != GameState::MAIN_MENU)
            DrawRectangle(0, 0, W, H, Fade(Color{8, 16, 48, 255}, 0.50f));
        return;
    }


    DrawRectangleGradientV(0, 0, W, H, Color{20, 24, 48, 255}, Color{80, 45, 95, 255});
    DrawRectangle(0, H - 110, W, 110, Color{25, 55, 30, 255});   // ground
    DrawTowerShape(120, H - 110, 260);
    DrawTowerShape(260, H - 110, 170);
    DrawTowerShape(W - 170, H - 110, 260);
    DrawTowerShape(W - 310, H - 110, 170);
}

void MainMenu::DrawMainScreen() const {
    if (kDrawTitleText) {
        // Title banner up in the sky
        DrawPanel(Rectangle{(kW - kTitleW) / 2.0f, kTitleY, kTitleW, kTitleH});
        const int top = static_cast<int>(kTitleY);
        TextCentered(Config::GameTitle, top + 22, 112, kGold);
        DrawDivider(Config::ScreenWidth / 2, top + 168, 380);
        TextCentered("Defend the kingdom. Build. Upgrade. Survive.", top + 188, 36, RAYWHITE);
    }
    m_startButton.Draw();
    m_howToButton.Draw();
    m_exitButton.Draw();
    m_developersButton.Draw();   // bottom-left
    m_creditsButton.Draw();      // bottom-right
}

void MainMenu::DrawHowToPlay() const {
    TextCentered("HOW TO PLAY", 60, 84, kGold);

    const Rectangle panel{(kW - 1300.0f) / 2.0f, 200.0f, 1300.0f, 600.0f};
    DrawPanel(panel);

    const Page& p = kPages[static_cast<std::size_t>(m_page)];
    TextCentered(p.title, 250, 66, kGold);
    DrawDivider(Config::ScreenWidth / 2, 345, 320);
    TextCentered(p.line1, 410, 40, RAYWHITE);
    TextCentered(p.line2, 500, 40, RAYWHITE);
    TextCentered(p.line3, 590, 40, RAYWHITE);

    const std::string indicator = "Page " + std::to_string(m_page + 1) + " / " + std::to_string(kPages.size());
    TextCentered(indicator.c_str(), 710, 32, kSoftText);

    m_prevButton.Draw();
    m_nextButton.Draw();
    m_backButton.Draw();
}

void MainMenu::DrawDevelopers() const {
    TextCentered("DEVELOPERS", 50, 90, kGold);

    const Rectangle panel{(kW - 1200.0f) / 2.0f, 180.0f, 1200.0f, 700.0f};
    DrawPanel(panel);
    TextCentered("The Team", 205, 48, RAYWHITE);
    DrawDivider(Config::ScreenWidth / 2, 272, 300);

    // 2 columns of name cards; an odd last card is centered on its own row
    const float cardW = 520.0f, cardH = 100.0f, gapX = 40.0f, gapY = 18.0f;
    const float gridX = (kW - (2.0f * cardW + gapX)) / 2.0f;
    const float gridY = 295.0f;
    const std::size_t count = kDevelopers.size();

    for (std::size_t i = 0; i < count; ++i) {
        const float row = static_cast<float>(i / 2);
        float x = gridX + static_cast<float>(i % 2) * (cardW + gapX);
        if (i == count - 1 && count % 2 == 1) x = (kW - cardW) / 2.0f;   // lone last card
        const float y = gridY + row * (cardH + gapY);

        DrawRectangleRec(Rectangle{x, y, cardW, cardH}, kCardFill);
        DrawRectangleLinesEx(Rectangle{x, y, cardW, cardH}, 3.0f, kGold);
        Ui::Text(kDevelopers[i].role, static_cast<int>(x) + 28, static_cast<int>(y) + 10, 26, kGold);
        Ui::Text(kDevelopers[i].name, static_cast<int>(x) + 28, static_cast<int>(y) + 46, 38, RAYWHITE);
    }
    m_backButton.Draw();
}

void MainMenu::DrawCredits() const {
    TextCentered("CREDITS", 70, 90, kGold);

    const Rectangle panel{(kW - 1300.0f) / 2.0f, 210.0f, 1300.0f, 620.0f};
    DrawPanel(panel);

    int y = 270;
    for (const char* line : kCredits) {
        TextCentered(line, y, 34, RAYWHITE);
        y += 85;
    }
    m_backButton.Draw();
}

void MainMenu::DrawRegistration() const {
    TextCentered("ENTER YOUR NAME", 200, 84, kGold);
    DrawDivider(Config::ScreenWidth / 2, 320, 340);
    TextCentered("Your name appears in the game and on the results screen.", 350, 32, RAYWHITE);

    m_nameInput.Draw(Rectangle{(kW - 700.0f) / 2.0f, 460.0f, 700.0f, 100.0f});
    TextCentered("Up to 12 characters. Press Enter to continue.", 575, 26, kSoftText);

    m_continueButton.Draw();
    m_backButton.Draw();
}

void MainMenu::DrawMapSelection() const {
    TextCentered("SELECT A MAP", 110, 84, kGold);
    const std::string hello = "Welcome, " + m_nameInput.GetText() + "!";
    TextCentered(hello.c_str(), 235, 36, RAYWHITE);

    for (int i = 0; i < MapCount; ++i) {
        const auto idx = static_cast<std::size_t>(i);
        const MapType type = static_cast<MapType>(i);
        const MapConfig& cfg = GetMapConfig(type);
        const Rectangle card = CardRect(i);

        m_mapButtons[idx].Draw();   
        // The real map picture inside the frame
        const Rectangle inner{card.x + 14.0f, card.y + 14.0f, card.width - 28.0f, card.height - 28.0f};
        if (m_previews[idx].IsLoaded()) {
            const Texture2D& tex = m_previews[idx].Get();
            const Rectangle src{0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};
            DrawTexturePro(tex, src, inner, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
        } else {
            DrawRectangleRec(inner, kPreviewColors[idx]);   
        }

        const int centerX = static_cast<int>(card.x + card.width / 2.0f);
        TextCenteredAt(cfg.difficultyName, centerX, static_cast<int>(card.y) - 62, 44, RAYWHITE);
        TextCenteredAt(ToString(type), centerX, static_cast<int>(card.y + card.height) + 20, 52, kGold);

        const std::string info = std::to_string(cfg.entranceCount) +
                                 (cfg.entranceCount == 1 ? " enemy entrance" : " enemy entrances") +
                                 "  |  " + std::to_string(cfg.startCoins) + " starting coins";
        TextCenteredAt(info.c_str(), centerX, static_cast<int>(card.y + card.height) + 90, 26, RAYWHITE);
    }
    m_backButton.Draw();
}