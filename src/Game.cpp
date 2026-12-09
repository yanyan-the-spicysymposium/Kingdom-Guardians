#include "Game.hpp"
#include "Constants.hpp"
#include "GameConfig.hpp"
#include "Path.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <raylib.h>
#include <string>

namespace {
    constexpr float kW = static_cast<float>(Config::ScreenWidth);
    constexpr float kH = static_cast<float>(Config::ScreenHeight);

    constexpr float kPanelW = 1260.0f;
    constexpr float kPanelH = 300.0f;
    constexpr float kCardW  = 390.0f;
    constexpr float kCardH  = 230.0f;
    constexpr float kCardGap = 30.0f;

    constexpr float kTowerPanelW = 1100.0f;
    constexpr float kTowerPanelH = 320.0f;

    constexpr float kPauseW = 700.0f;
    constexpr float kPauseH = 560.0f;
    constexpr float kPauseX = (kW - kPauseW) / 2.0f;
    constexpr float kPauseY = 250.0f;
    constexpr float kPBtnW  = 420.0f;
    constexpr float kPBtnH  = 76.0f;
    constexpr float kPBtnX  = (kW - kPBtnW) / 2.0f;

    constexpr float kBossBannerTime = 3.0f;
    constexpr float kBossBannerY    = 230.0f;
    constexpr float kBossBannerH    = 190.0f;

    const std::array<const char*, TowerLineCount> kLineLabels = {"Cannon", "Bazooka", "Big Gun"};

    void DrawCentered(const char* text, float centerX, float y, int size, Color color) {
        Ui::Text(text, static_cast<int>(centerX) - Ui::Width(text, size) / 2,
                 static_cast<int>(y), size, color);
    }

    void DrawFit(const char* text, int x, int y, int maxWidth, int size, Color color) {
        while (size > 14 && Ui::Width(text, size) > maxWidth) --size;
        Ui::Text(text, x, y, size, color);
    }

    Color AccentColor(MapType map) {
        switch (map) {
            case MapType::FOREST: return Color{110, 200, 110, 255};
            case MapType::DESERT: return Color{235, 195, 110, 255};
            case MapType::DEVIL:  return Color{225, 70, 60, 255};
        }
        return GOLD;
    }
}

WindowGuard::WindowGuard(int width, int height, const char* title) {
    InitWindow(width, height, title);
}

WindowGuard::~WindowGuard() {
    CloseWindow();
}

Game::Game()
    : m_window(Config::ScreenWidth, Config::ScreenHeight, Config::GameTitle),
      m_startWaveButton(Rectangle{620.0f, 8.0f, 250.0f, 54.0f}, "Start Wave"),
      m_pauseButton(Rectangle{1710.0f, 8.0f, 190.0f, 54.0f}, "Pause"),
      m_resultPrimary(Rectangle{(kW - 420.0f) / 2.0f, 620.0f, 420.0f, 76.0f}, "Restart"),
      m_resultMenu(Rectangle{(kW - 420.0f) / 2.0f, 710.0f, 420.0f, 76.0f}, "Main Menu"),
      m_resultExit(Rectangle{(kW - 420.0f) / 2.0f, 800.0f, 420.0f, 76.0f}, "Exit Game"),
      m_pauseResume(Rectangle{kPBtnX, kPauseY + 150.0f, kPBtnW, kPBtnH}, "Resume"),
      m_pauseRestart(Rectangle{kPBtnX, kPauseY + 240.0f, kPBtnW, kPBtnH}, "Restart"),
      m_pauseMenu(Rectangle{kPBtnX, kPauseY + 330.0f, kPBtnW, kPBtnH}, "Main Menu"),
      m_pauseExit(Rectangle{kPBtnX, kPauseY + 420.0f, kPBtnW, kPBtnH}, "Exit Game"),
      m_confirmYes(Rectangle{kW / 2.0f - 330.0f, kPauseY + 330.0f, 300.0f, kPBtnH}, "Yes"),
      m_confirmNo(Rectangle{kW / 2.0f + 30.0f, kPauseY + 330.0f, 300.0f, kPBtnH}, "No") {
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    ToggleBorderlessWindowed();
    ShowCursor();
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    m_maps.reserve(MapCount);
    for (int i = 0; i < MapCount; ++i)
        m_maps.emplace_back(static_cast<MapType>(i));
}

void Game::Run() {
    while (!m_shouldQuit && !WindowShouldClose()) {
        const float dt = GetFrameTime();
        Update(dt);
        SyncMusic();
        m_audio.Update();

        BeginDrawing();
        ClearBackground(BLACK);
        Draw();
        EndDrawing();
    }
}

void Game::SyncMusic() {
    Track wanted = Track::MENU;
    switch (m_state) {
        case GameState::PLAYING:
        case GameState::PAUSED:
            wanted = static_cast<Track>(1 + static_cast<int>(m_map));
            break;
        case GameState::GAME_OVER:
        case GameState::VICTORY:
            wanted = Track::NONE;
            break;
        default:
            wanted = Track::MENU;
            break;
    }
    m_audio.SetTrack(wanted);
    m_audio.SetPaused(m_state == GameState::PAUSED);
}

void Game::StartGame(MapType map) {
    m_map = map;
    m_enemies.clear();
    m_projectiles.Clear();
    m_towers.Reset(map, GetTowerSlots(map));
    m_cheats.Reset();
    m_waves.Reset(map, static_cast<int>(GetPaths(map).size()));
    m_coins = GetMapConfig(map).startCoins;
    m_kingdomHealth = Rules::KingdomMaxHealth;
    m_enemiesDefeated = 0;
    m_nextEnemyId = 0;
    m_hoveredSlot = m_selectedSlot = m_selectedTower = m_hoveredCard = -1;
    m_upgradeHovered = false;
    m_testKind = 0;
    m_messageTimer = 0.0f;
    m_bossBannerTimer = 0.0f;
    m_bossBannerWave = 0;
    m_bossBarType = BossType::NONE;
    m_bossBarHealth = 0.0f;
    m_bossBarMaxHealth = 0.0f;
    m_bossBarDisplayedHealth = 0.0f;
    m_debugPoints.clear();
    m_pauseView = PauseView::MENU;
    m_pending = PendingAction::NONE;
    m_startWaveButton.SetLabel("Start Wave");
    m_state = GameState::PLAYING;
}

void Game::OpenPause() {
    m_selectedSlot = m_selectedTower = -1;
    m_hoveredSlot = m_hoveredCard = -1;
    m_upgradeHovered = false;
    m_pauseView = PauseView::MENU;
    m_pending = PendingAction::NONE;
    m_state = GameState::PAUSED;
}

void Game::Update(float dt) {
    if ((m_state == GameState::PLAYING || m_state == GameState::PAUSED) && IsKeyPressed(KEY_M))
        m_audio.ToggleMute();

    switch (m_state) {
        case GameState::MAIN_MENU:
        case GameState::HOW_TO_PLAY:
        case GameState::DEVELOPERS:
        case GameState::CREDITS:
        case GameState::PLAYER_REGISTRATION:
        case GameState::MAP_SELECTION: {
            const MenuAction action = m_menu.Update(m_state);
            if (action == MenuAction::START_GAME)  StartGame(m_menu.GetSelectedMap());
            else if (action == MenuAction::QUIT)   m_shouldQuit = true;
            break;
        }
        case GameState::PLAYING:
            UpdatePlaying(dt);
            break;
        case GameState::PAUSED:
            UpdatePaused();
            break;
        case GameState::GAME_OVER:
        case GameState::VICTORY:
            UpdateResults();
            break;
    }
}

void Game::UpdatePlaying(float dt) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (m_cheats.HasSelectedElement()) {
            m_cheats.CancelSelection();
            return;
        }
        if (m_selectedSlot >= 0 || m_selectedTower >= 0) {
            m_selectedSlot = m_selectedTower = -1;
        } else {
            OpenPause();
            return;
        }
    }

    m_pauseButton.Update();
    if (m_pauseButton.IsClicked()) {
        OpenPause();
        return;
    }

    if (IsKeyPressed(KEY_F1)) m_debugOverlay = !m_debugOverlay;
    if (!m_cheats.IsUnlocked()) {
        int arrowKey = 0;
        if (IsKeyPressed(KEY_UP))         arrowKey = KEY_UP;
        else if (IsKeyPressed(KEY_DOWN))  arrowKey = KEY_DOWN;
        else if (IsKeyPressed(KEY_LEFT))  arrowKey = KEY_LEFT;
        else if (IsKeyPressed(KEY_RIGHT)) arrowKey = KEY_RIGHT;
        if (arrowKey != 0 && m_cheats.RegisterArrowKey(arrowKey))
            ShowMessage("Cheats unlocked!", true);
    }

    if (m_cheats.IsUnlocked()) {
        if (IsKeyPressed(KEY_G)) {
            m_coins += 500;
            ShowMessage("+500 gold!", true);
        }
        if (IsKeyPressed(KEY_T)) {
            m_cheats.MaximizePlacedTowers(m_towers);
            ShowMessage("All placed towers are now max level!", true);
        }
        const auto selectElement = [this](ElementalType type) {
            m_cheats.SelectElement(type);
            m_selectedSlot = m_selectedTower = -1;
            if (m_cheats.HasSelectedElement())
                ShowMessage(std::string(m_cheats.SelectedElementName()) + " selected - click near a path", true);
            else
                ShowMessage("Elemental selection cancelled", true);
        };
        if (IsKeyPressed(KEY_ONE))   selectElement(ElementalType::FIRE);
        if (IsKeyPressed(KEY_TWO))   selectElement(ElementalType::ICE);
        if (IsKeyPressed(KEY_THREE)) selectElement(ElementalType::WATER);
        if (IsKeyPressed(KEY_FOUR))  selectElement(ElementalType::EARTH);
    }
    if (m_debugOverlay && IsKeyPressed(KEY_SPACE)) SpawnTestEnemies();

    if (m_messageTimer > 0.0f)    m_messageTimer    -= dt;
    if (m_bossBannerTimer > 0.0f) m_bossBannerTimer -= dt;

    m_startWaveButton.SetLabel(m_waves.CurrentWave() == 0 ? "Start Wave" : "Next Wave");
    m_startWaveButton.SetEnabled(m_waves.CanStartWave());
    m_startWaveButton.Update();
    if (m_startWaveButton.IsClicked()) TryStartWave();

    UpdateBattle(dt);
    if (m_state != GameState::PLAYING) return;

    if (m_debugOverlay && !m_cheats.HasSelectedElement()) {
        m_hoveredSlot = m_hoveredCard = -1;
        m_upgradeHovered = false;
        UpdateDebugTools();
    } else {
        UpdateBuilding();
    }
}

void Game::UpdatePaused() {
    if (m_pauseView == PauseView::MENU) {
        m_pauseResume.Update();
        m_pauseRestart.Update();
        m_pauseMenu.Update();
        m_pauseExit.Update();

        if (IsKeyPressed(KEY_ESCAPE) || m_pauseResume.IsClicked()) {
            m_state = GameState::PLAYING;
        } else if (m_pauseRestart.IsClicked()) {
            m_pending = PendingAction::RESTART;
            m_pauseView = PauseView::CONFIRM;
        } else if (m_pauseMenu.IsClicked()) {
            m_pending = PendingAction::MAIN_MENU;
            m_pauseView = PauseView::CONFIRM;
        } else if (m_pauseExit.IsClicked()) {
            m_pending = PendingAction::EXIT;
            m_pauseView = PauseView::CONFIRM;
        }
        return;
    }

    m_confirmYes.Update();
    m_confirmNo.Update();

    if (IsKeyPressed(KEY_ESCAPE) || m_confirmNo.IsClicked()) {
        m_pending = PendingAction::NONE;
        m_pauseView = PauseView::MENU;
    } else if (m_confirmYes.IsClicked()) {
        const PendingAction action = m_pending;
        m_pending = PendingAction::NONE;
        m_pauseView = PauseView::MENU;
        switch (action) {
            case PendingAction::RESTART:   StartGame(m_map);           break;
            case PendingAction::MAIN_MENU: m_state = GameState::MAIN_MENU; break;
            case PendingAction::EXIT:      m_shouldQuit = true;        break;
            case PendingAction::NONE:      break;
        }
    }
}

void Game::TryStartWave() {
    if (GetPaths(m_map).empty()) {
        ShowMessage("No enemy path for this map yet", false);
        return;
    }
    if (!m_waves.CanStartWave()) return;
    m_waves.StartNextWave();
    Audio::Play(Sfx::WAVE_START);

    const int wave = m_waves.CurrentWave();
    if (wave % 5 == 0) {
        m_bossBannerTimer = kBossBannerTime;
        m_bossBannerWave = wave;
    } else {
        ShowMessage("Wave " + std::to_string(wave) + " begins!", true);
    }
}

void Game::SpawnTestEnemies() {
    const std::vector<WaypointPath>& paths = GetPaths(m_map);
    if (paths.empty()) return;
    for (const WaypointPath& path : paths)
        m_enemies.emplace_back(&path, m_testKind, m_nextEnemyId++);
    m_testKind = (m_testKind + 1) % 3;
}

void Game::UpdateBattle(float dt) {
    std::vector<SpawnRequest> spawns;
    m_waves.Update(dt, spawns);
    const std::vector<WaypointPath>& paths = GetPaths(m_map);
    if (!paths.empty()) {
        for (const SpawnRequest& s : spawns) {
            m_enemies.emplace_back(&paths[static_cast<std::size_t>(s.entrance) % paths.size()],
                                   s.kind, m_nextEnemyId++, s.healthScale, s.bossType);
            if (s.kind == 2) Audio::Play(Sfx::BOSS);
        }
    }

    m_cheats.Update(dt, m_enemies);
    for (Enemy& e : m_enemies) e.Update(dt);
    m_towers.Update(dt, m_enemies, m_projectiles);
    m_projectiles.Update(dt, m_enemies);

    if (m_projectiles.TakeFiredCount() > 0)  Audio::Play(Sfx::SHOOT);
    const int impacts = m_projectiles.TakeImpactCount();
    if (impacts > 0) {
        m_coins += impacts * Rules::CoinPerHit;
        Audio::Play(Sfx::HIT);
    }

    bool anyDefeated = false;
    bool kingdomHit = false;
    for (const Enemy& e : m_enemies) {
        if (e.IsDead()) {
            m_coins += e.GetReward();
            ++m_enemiesDefeated;
            anyDefeated = true;
        } else if (e.HasReachedEnd()) {
            m_kingdomHealth = std::max(0, m_kingdomHealth - e.GetDamage());
            kingdomHit = true;
        }
    }
    if (anyDefeated) Audio::Play(Sfx::DEFEAT);
    if (kingdomHit)  Audio::Play(Sfx::KINGDOM_HIT);

    m_enemies.erase(
        std::remove_if(m_enemies.begin(), m_enemies.end(),
                       [](const Enemy& e) { return e.IsDead() || e.HasReachedEnd(); }),
        m_enemies.end());

    const Enemy* activeBoss = nullptr;
    for (const Enemy& e : m_enemies) {
        if (e.GetBossType() != BossType::NONE) {
            activeBoss = &e;
            break;
        }
    }
    if (activeBoss == nullptr) {
        m_bossBarType = BossType::NONE;
        m_bossBarHealth = 0.0f;
        m_bossBarMaxHealth = 0.0f;
        m_bossBarDisplayedHealth = 0.0f;
    } else {
        if (m_bossBarType != activeBoss->GetBossType()) {
            m_bossBarType = activeBoss->GetBossType();
            m_bossBarDisplayedHealth = activeBoss->GetMaxHealth();
        }
        m_bossBarHealth = activeBoss->GetHealth();
        m_bossBarMaxHealth = activeBoss->GetMaxHealth();
        const float blend = std::clamp(dt * 8.0f, 0.0f, 1.0f);
        m_bossBarDisplayedHealth +=
            (m_bossBarHealth - m_bossBarDisplayedHealth) * blend;
    }

    if (m_kingdomHealth <= 0) {
        m_selectedSlot = m_selectedTower = -1;
        Audio::Play(Sfx::GAME_OVER);
        m_state = GameState::GAME_OVER;
        return;
    }

    if (m_waves.IsRunning() && m_waves.AllSpawned() && m_enemies.empty()) {
        m_waves.FinishWave();
        if (m_waves.IsFinalWaveDone()) {
            m_selectedSlot = m_selectedTower = -1;
            Audio::Play(Sfx::VICTORY);
            m_state = GameState::VICTORY;
        } else {
            const int bonus = 25 + 5 * m_waves.CurrentWave();
            m_coins += bonus;
            Audio::Play(Sfx::WAVE_CLEAR);
            ShowMessage("Wave Completed! Prepare for the Next Wave.  +" +
                        std::to_string(bonus) + " coins", true);
        }
    }
}

void Game::UpdateResults() {
    m_resultPrimary.SetLabel(m_state == GameState::VICTORY ? "Play Again" : "Restart");
    m_resultPrimary.Update();
    m_resultMenu.Update();
    m_resultExit.Update();

    if (m_resultPrimary.IsClicked())   StartGame(m_map);
    else if (m_resultMenu.IsClicked()) m_state = GameState::MAIN_MENU;
    else if (m_resultExit.IsClicked()) m_shouldQuit = true;
}

void Game::UpdateBuilding() {
    const Vector2 mouse = GetMousePosition();
    const bool shopOpen  = m_selectedSlot >= 0;
    const bool towerOpen = m_selectedTower >= 0;

    Rectangle panel{};
    if (shopOpen)       panel = ShopPanelRect();
    else if (towerOpen) panel = TowerPanelRect();
    const bool overPanel = (shopOpen || towerOpen) && CheckCollisionPointRec(mouse, panel);

    m_hoveredCard = -1;
    m_upgradeHovered = false;
    if (overPanel && shopOpen) {
        for (int i = 0; i < TowerLineCount; ++i)
            if (CheckCollisionPointRec(mouse, ShopCardRect(i))) m_hoveredCard = i;
    }
    if (overPanel && towerOpen && m_towers.GetTower(m_selectedTower).CanUpgrade())
        m_upgradeHovered = CheckCollisionPointRec(mouse, UpgradeButtonRect());

    m_hoveredSlot = -1;
    if (mouse.y >= Config::HudHeight && !overPanel)
        m_hoveredSlot = m_towers.FindSlotAt(CurrentMap(), mouse);

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;

    if (overPanel) {
        if (shopOpen) {
            if (m_hoveredCard >= 0) TryBuy(m_hoveredCard);
        } else if (m_upgradeHovered) {
            TryUpgrade();
        }
        return;
    }

    if (m_cheats.HasSelectedElement() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        const std::string elementalName = m_cheats.SelectedElementName();
        const ElementalPlacement result = m_cheats.PlaceSelected(
            CurrentMap().ToMap(mouse), GetPaths(m_map), m_enemies);
        if (result == ElementalPlacement::PLACED)
            ShowMessage(elementalName + " elemental placed!", true);
        else if (result == ElementalPlacement::INVALID)
            ShowMessage("Place the elemental closer to a path", false);
        return;
    }

    m_selectedSlot = m_hoveredSlot;
    m_selectedTower = -1;
    if (m_hoveredSlot < 0 && mouse.y >= Config::HudHeight)
        m_selectedTower = m_towers.FindTowerAt(CurrentMap(), mouse);
}

void Game::TryBuy(int line) {
    const MapConfig& cfg = GetMapConfig(m_map);
    const int price = cfg.towerPrice[static_cast<std::size_t>(line)];

    if (m_coins < price) {
        ShowMessage("Not enough coins!", false);
        return;
    }
    m_coins -= price;
    m_towers.Place(m_selectedSlot, line);
    Audio::Play(Sfx::PLACE);
    ShowMessage(std::string(cfg.towerNames[static_cast<std::size_t>(line)][0]) + " built!", true);
    m_selectedSlot = -1;
    m_hoveredSlot = -1;
}

void Game::TryUpgrade() {
    if (m_selectedTower < 0) return;
    const Tower& before = m_towers.GetTower(m_selectedTower);

    if (!before.CanUpgrade()) {
        ShowMessage("Already at maximum level!", false);
        return;
    }
    const int cost = before.GetUpgradeCost();
    if (m_coins < cost) {
        ShowMessage("Not enough coins to upgrade!", false);
        return;
    }
    m_coins -= cost;
    m_towers.UpgradeTower(m_selectedTower);
    Audio::Play(Sfx::UPGRADE);
    ShowMessage(std::string(m_towers.GetTower(m_selectedTower).GetName()) + " upgraded!", true);
}

void Game::ShowMessage(const std::string& text, bool good) {
    m_message = text;
    m_messageGood = good;
    m_messageTimer = 2.5f;
    if (!good) Audio::Play(Sfx::ERROR_BUZZ);
}

void Game::UpdateDebugTools() {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        const Vector2 p = CurrentMap().ToMap(GetMousePosition());
        if (p.x >= 0.0f && p.x <= Config::MapWidth && p.y >= 0.0f && p.y <= Config::MapHeight) {
            m_debugPoints.push_back(Vector2{std::round(p.x), std::round(p.y)});
            TraceLog(LOG_INFO, "Map point: {%d, %d}",
                     static_cast<int>(std::round(p.x)), static_cast<int>(std::round(p.y)));
        }
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !m_debugPoints.empty()) m_debugPoints.pop_back();
}

Rectangle Game::ShopPanelRect() const {
    const Vector2 s = CurrentMap().ToScreen(m_towers.SlotPosition(m_selectedSlot));
    const float x = (kW - kPanelW) / 2.0f;
    const float y = (s.y > kH * 0.5f) ? static_cast<float>(Config::HudHeight) + 20.0f
                                      : kH - kPanelH - 20.0f;
    return Rectangle{x, y, kPanelW, kPanelH};
}

Rectangle Game::ShopCardRect(int index) const {
    const Rectangle p = ShopPanelRect();
    const float total = static_cast<float>(TowerLineCount) * kCardW +
                        static_cast<float>(TowerLineCount - 1) * kCardGap;
    return Rectangle{p.x + (p.width - total) / 2.0f + static_cast<float>(index) * (kCardW + kCardGap),
                     p.y + 55.0f, kCardW, kCardH};
}

Rectangle Game::TowerPanelRect() const {
    const Vector2 s = CurrentMap().ToScreen(m_towers.GetTower(m_selectedTower).GetPosition());
    const float x = (kW - kTowerPanelW) / 2.0f;
    const float y = (s.y > kH * 0.5f) ? static_cast<float>(Config::HudHeight) + 20.0f
                                      : kH - kTowerPanelH - 20.0f;
    return Rectangle{x, y, kTowerPanelW, kTowerPanelH};
}

Rectangle Game::UpgradeButtonRect() const {
    const Rectangle p = TowerPanelRect();
    return Rectangle{p.x + 720.0f, p.y + 215.0f, 350.0f, 70.0f};
}

void Game::Draw() const {
    switch (m_state) {
        case GameState::PLAYING:
            DrawPlaying();
            break;
        case GameState::PAUSED:
            DrawPaused();
            break;
        case GameState::GAME_OVER:
        case GameState::VICTORY:
            DrawResults();
            break;
        default:
            m_menu.Draw(m_state);
            break;
    }
}

void Game::DrawPlaying() const {
    CurrentMap().Draw();
    m_cheats.Draw(CurrentMap());
    m_towers.Draw(CurrentMap(), m_assets, m_hoveredSlot, m_selectedSlot, m_selectedTower, m_debugOverlay);
    for (const Enemy& e : m_enemies)
        e.Draw(CurrentMap(), e.GetBossType() == BossType::NONE
                                 ? m_assets.Enemy(m_map, e.GetKind())
                                 : m_assets.Boss(e.GetBossType()));
    m_projectiles.Draw(CurrentMap(), m_assets, m_map);
    m_cheats.DrawTargeting(CurrentMap(), GetMousePosition());
    if (m_selectedSlot >= 0)       DrawShop();
    else if (m_selectedTower >= 0) DrawTowerPanel();
    DrawMessage();
    DrawBossBanner();
    DrawHud();
    DrawBossHealthBar();
    if (m_debugOverlay) DrawDebugOverlay();
}

void Game::DrawBossBanner() const {
    if (m_bossBannerTimer <= 0.0f) return;

    const float elapsed = kBossBannerTime - m_bossBannerTimer;
    const float alpha = std::clamp(std::min(elapsed / 0.4f, m_bossBannerTimer / 0.6f), 0.0f, 1.0f);

    const bool finalBoss = (m_bossBannerWave >= TotalWaves);
    const float pulse = 1.0f + 0.04f * std::sin(static_cast<float>(GetTime()) * 8.0f);

    DrawRectangle(0, static_cast<int>(kBossBannerY), Config::ScreenWidth,
                  static_cast<int>(kBossBannerH), Fade(Color{70, 8, 8, 255}, 0.88f * alpha));
    DrawRectangle(0, static_cast<int>(kBossBannerY), Config::ScreenWidth, 5, Fade(GOLD, alpha));
    DrawRectangle(0, static_cast<int>(kBossBannerY + kBossBannerH) - 5, Config::ScreenWidth, 5, Fade(GOLD, alpha));

    const char* title = finalBoss ? "FINAL BOSS WAVE" : "BOSS WAVE";
    const int size = static_cast<int>(104.0f * pulse);
    const float cx = kW / 2.0f;
    DrawCentered(title, cx + 4.0f, kBossBannerY + 18.0f + 4.0f, size, Fade(BLACK, 0.7f * alpha));
    DrawCentered(title, cx, kBossBannerY + 18.0f, size, Fade(Color{255, 85, 60, 255}, alpha));

    const std::string sub = "WAVE " + std::to_string(m_bossBannerWave) + " / " + std::to_string(TotalWaves);
    DrawCentered(sub.c_str(), cx, kBossBannerY + 138.0f, 40, Fade(GOLD, alpha));
}

void Game::DrawBossHealthBar() const {
    if (m_bossBarType == BossType::NONE || m_bossBarMaxHealth <= 0.0f) return;

    const BossStats& boss = GetBossStats(m_bossBarType);
    const bool wave20 = m_bossBarType == BossType::SUN_PHARAOH ||
                        m_bossBarType == BossType::IRONFANG_WARLORD ||
                        m_bossBarType == BossType::INFERNAL_OVERLORD;
    const float pulse = wave20 ? 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 5.0f) : 0.0f;
    const Rectangle panel{(kW - 760.0f) / 2.0f, 76.0f, 760.0f, 58.0f};
    const Rectangle bar{panel.x + 14.0f, panel.y + 35.0f, panel.width - 28.0f, 12.0f};
    const Color frame = wave20 ? Color{255, static_cast<unsigned char>(150.0f + 70.0f * pulse), 55, 255}
                               : Color{235, 195, 110, 255};
    const Color fill = wave20 ? Color{210, 35, 40, 255} : Color{190, 60, 45, 255};
    const float ratio = std::clamp(m_bossBarDisplayedHealth / m_bossBarMaxHealth, 0.0f, 1.0f);

    DrawRectangleRec(panel, Color{22, 12, 12, 235});
    DrawRectangleLinesEx(panel, 2.0f + pulse, frame);
    Ui::Text(boss.name, static_cast<int>(panel.x + 16.0f),
             static_cast<int>(panel.y + 4.0f), 24, frame);
    const int hp = std::max(0, static_cast<int>(std::ceil(m_bossBarHealth)));
    const int maxHp = static_cast<int>(std::ceil(m_bossBarMaxHealth));
    const int percent = static_cast<int>(std::round(
        std::clamp(m_bossBarHealth / m_bossBarMaxHealth, 0.0f, 1.0f) * 100.0f));
    const std::string hpText = std::to_string(hp) + " / " + std::to_string(maxHp) +
                               "  (" + std::to_string(percent) + "%)";
    const int hpWidth = Ui::Width(hpText.c_str(), 22);
    Ui::Text(hpText.c_str(), static_cast<int>(panel.x + panel.width - hpWidth - 16.0f),
             static_cast<int>(panel.y + 5.0f), 22, RAYWHITE);
    DrawRectangleRec(bar, Color{0, 0, 0, 220});
    DrawRectangleRec(Rectangle{bar.x + 2.0f, bar.y + 2.0f,
                               (bar.width - 4.0f) * ratio, bar.height - 4.0f}, fill);
    DrawRectangleLinesEx(bar, 1.0f, frame);
}

void Game::DrawPaused() const {
    DrawPlaying();
    DrawRectangle(0, 0, Config::ScreenWidth, Config::ScreenHeight, Fade(BLACK, 0.65f));

    const Color accent = AccentColor(m_map);
    const Rectangle panel{kPauseX, kPauseY, kPauseW, kPauseH};
    DrawRectangleRec(panel, Color{30, 22, 14, 250});
    DrawRectangleLinesEx(panel, 5.0f, accent);
    DrawRectangleLinesEx(Rectangle{panel.x + 10, panel.y + 10, panel.width - 20, panel.height - 20},
                         2.0f, Fade(accent, 0.5f));

    if (m_pauseView == PauseView::MENU) {
        DrawCentered("PAUSED", kW / 2.0f, kPauseY + 30.0f, 80, accent);
        DrawCentered(ToString(m_map), kW / 2.0f, kPauseY + 115.0f, 30, RAYWHITE);
        m_pauseResume.Draw();
        m_pauseRestart.Draw();
        m_pauseMenu.Draw();
        m_pauseExit.Draw();
        return;
    }

    const char* question = "";
    const char* detail = "";
    switch (m_pending) {
        case PendingAction::RESTART:
            question = "Restart this map?";
            detail   = "All progress on this map will be lost.";
            break;
        case PendingAction::MAIN_MENU:
            question = "Return to the main menu?";
            detail   = "Your current game will be lost.";
            break;
        case PendingAction::EXIT:
            question = "Exit the game?";
            detail   = "Your current game will be lost.";
            break;
        case PendingAction::NONE:
            break;
    }
    DrawCentered("ARE YOU SURE?", kW / 2.0f, kPauseY + 40.0f, 64, accent);
    DrawCentered(question, kW / 2.0f, kPauseY + 170.0f, 44, RAYWHITE);
    DrawCentered(detail, kW / 2.0f, kPauseY + 240.0f, 30, Color{200, 170, 90, 255});
    m_confirmYes.Draw();
    m_confirmNo.Draw();
}

void Game::DrawShop() const {
    const MapConfig& cfg = GetMapConfig(m_map);
    const Rectangle p = ShopPanelRect();
    DrawRectangleRec(p, Color{35, 24, 14, 240});
    DrawRectangleLinesEx(p, 4.0f, GOLD);
    DrawCentered("Choose a tower", p.x + p.width / 2.0f, p.y + 10.0f, 36, GOLD);

    for (int i = 0; i < TowerLineCount; ++i) {
        const auto idx = static_cast<std::size_t>(i);
        const Rectangle c = ShopCardRect(i);
        const bool hot = (i == m_hoveredCard);
        const int price = cfg.towerPrice[idx];
        const bool canAfford = m_coins >= price;
        const float cx = c.x + c.width / 2.0f;

        DrawRectangleRec(c, hot ? Color{170, 115, 45, 255} : Color{90, 60, 30, 255});
        DrawRectangleLinesEx(c, hot ? 5.0f : 3.0f, hot ? GOLD : Color{40, 25, 10, 255});

        const Vector2 anchor{cx, c.y + 122.0f};
        const Texture2D* tex = m_assets.Tower(m_map, i, 0);
        if (tex) DrawSpriteBottom(*tex, anchor, 105.0f);
        else     DrawMissingSprite(anchor, 105.0f);

        DrawCentered(kLineLabels[idx], cx, c.y + 128.0f, 24, Color{200, 170, 90, 255});
        DrawCentered(cfg.towerNames[idx][0], cx, c.y + 154.0f, 32, RAYWHITE);
        const std::string priceText = std::to_string(price) + " coins";
        DrawCentered(priceText.c_str(), cx, c.y + 192.0f, 30,
                     canAfford ? GOLD : Color{235, 85, 85, 255});
    }
}

void Game::DrawTowerPanel() const {
    const Tower& t = m_towers.GetTower(m_selectedTower);
    const Rectangle p = TowerPanelRect();
    const int px = static_cast<int>(p.x);
    const int py = static_cast<int>(p.y);

    DrawRectangleRec(p, Color{35, 24, 14, 245});
    DrawRectangleLinesEx(p, 4.0f, GOLD);

    DrawRectangle(px + 30, py + 30, 200, 260, Color{90, 60, 30, 255});
    DrawRectangleLines(px + 30, py + 30, 200, 260, Color{40, 25, 10, 255});
    const Vector2 anchor{static_cast<float>(px) + 130.0f, static_cast<float>(py) + 240.0f};
    const Texture2D* tex = m_assets.Tower(m_map, t.GetLine(), t.GetLevel() - 1);
    if (tex) DrawSpriteBottom(*tex, anchor, 190.0f);
    else     DrawMissingSprite(anchor, 190.0f);

    DrawFit(t.GetName(), px + 260, py + 22, 800, 46, GOLD);
    const std::string level = "Level " + std::to_string(t.GetLevel()) + " / " + std::to_string(TowerLevelCount);
    Ui::Text(level.c_str(), px + 260, py + 80, 30, RAYWHITE);

    const TowerStats& now = t.GetStats();
    const TowerStats* next = t.GetNextStats();
    const Color green{120, 235, 120, 255};

    struct Row { const char* label; std::string current; std::string upgraded; };
    const auto fmt = [](float v, int decimals) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), decimals == 0 ? "%.0f" : "%.1f", static_cast<double>(v));
        return std::string(buf);
    };
    const std::array<Row, 3> rows = {{
        {"Damage",    fmt(now.damage, 0), next ? fmt(next->damage, 0) : ""},
        {"Range",     fmt(now.range, 0),  next ? fmt(next->range, 0) : ""},
        {"Fire rate", fmt(1.0f / now.fireInterval, 1) + "/s",
                      next ? fmt(1.0f / next->fireInterval, 1) + "/s" : ""}
    }};
    int y = py + 135;
    for (const Row& r : rows) {
        Ui::Text(r.label, px + 260, y, 30, Color{200, 170, 90, 255});
        Ui::Text(r.current.c_str(), px + 450, y, 30, RAYWHITE);
        if (next) {
            const std::string up = "-> " + r.upgraded;
            Ui::Text(up.c_str(), px + 540, y, 30, green);
        }
        y += 50;
    }

    if (!t.CanUpgrade()) {
        DrawCentered("MAX LEVEL", p.x + 895.0f, p.y + 200.0f, 56, GOLD);
        return;
    }
    Ui::Text("Upgrade to:", px + 720, py + 100, 26, Color{200, 170, 90, 255});
    DrawFit(t.GetNextName(), px + 720, py + 135, 350, 34, RAYWHITE);

    const int cost = t.GetUpgradeCost();
    const bool canAfford = m_coins >= cost;
    const Rectangle b = UpgradeButtonRect();
    Color fill = canAfford ? Color{90, 60, 30, 255} : Color{70, 45, 45, 255};
    if (m_upgradeHovered && canAfford) fill = Color{170, 115, 45, 255};
    DrawRectangleRec(b, fill);
    DrawRectangleLinesEx(b, m_upgradeHovered ? 5.0f : 3.0f,
                         m_upgradeHovered ? GOLD : Color{40, 25, 10, 255});
    const std::string label = "Upgrade - " + std::to_string(cost) + " coins";
    DrawCentered(label.c_str(), b.x + b.width / 2.0f, b.y + 17.0f, 32,
                 canAfford ? RAYWHITE : Color{235, 110, 110, 255});
}

void Game::DrawMessage() const {
    if (m_messageTimer <= 0.0f) return;
    const float alpha = std::min(1.0f, m_messageTimer / 0.5f);
    const int size = 44;
    const int w = Ui::Width(m_message.c_str(), size);
    const int x = (Config::ScreenWidth - w) / 2;
    const int y = Config::ScreenHeight / 2 - 30;

    DrawRectangle(x - 30, y - 12, w + 60, size + 24, Fade(BLACK, 0.7f * alpha));
    const Color base = m_messageGood ? Color{120, 235, 120, 255} : Color{245, 95, 95, 255};
    Ui::Text(m_message.c_str(), x, y, size, Fade(base, alpha));
}

void Game::DrawHud() const {
    DrawRectangle(0, 0, Config::ScreenWidth, Config::HudHeight, Color{40, 28, 16, 225});
    DrawRectangle(0, Config::HudHeight - 4, Config::ScreenWidth, 4, GOLD);

    const std::string player = "Player: " + m_menu.GetUsername();
    Ui::Text(player.c_str(), 20, 18, 34, GOLD);

    const std::string coins = "Coins: " + std::to_string(m_coins);
    Ui::Text(coins.c_str(), 385, 18, 34, GOLD);

    m_startWaveButton.Draw();

    const std::string wave = "WAVE " + std::to_string(m_waves.CurrentWave()) + " / " + std::to_string(TotalWaves);
    Ui::Text(wave.c_str(), 910, 10, 34, RAYWHITE);
    const float total = static_cast<float>(std::max<std::size_t>(1, m_waves.TotalCount()));
    const float prog = m_waves.IsRunning() ? static_cast<float>(m_waves.SpawnedCount()) / total : 0.0f;
    DrawRectangle(910, 54, 230, 6, Color{0, 0, 0, 160});
    DrawRectangle(910, 54, static_cast<int>(230.0f * prog), 6, Color{240, 170, 40, 255});

    const float ratio = std::clamp(static_cast<float>(m_kingdomHealth) / static_cast<float>(Rules::KingdomMaxHealth), 0.0f, 1.0f);
    Ui::Text("Kingdom", 1170, 18, 30, RAYWHITE);
    const Rectangle bar{1330.0f, 18.0f, 290.0f, 32.0f};
    DrawRectangleRec(bar, Color{0, 0, 0, 200});
    const Color fill = ratio > 0.5f ? Color{90, 220, 90, 255}
                     : ratio > 0.25f ? Color{240, 170, 40, 255}
                                     : Color{235, 70, 70, 255};
    DrawRectangleRec(Rectangle{bar.x + 3.0f, bar.y + 3.0f, (bar.width - 6.0f) * ratio, bar.height - 6.0f}, fill);
    DrawRectangleLinesEx(bar, 2.0f, GOLD);
    const std::string hp = std::to_string(m_kingdomHealth) + " / " + std::to_string(Rules::KingdomMaxHealth);
    DrawCentered(hp.c_str(), bar.x + bar.width / 2.0f, bar.y + 3.0f, 24, RAYWHITE);

    m_pauseButton.Draw();
}

void Game::DrawResults() const {
    DrawPlaying();
    DrawRectangle(0, 0, Config::ScreenWidth, Config::ScreenHeight, Fade(BLACK, 0.7f));

    const bool victory = (m_state == GameState::VICTORY);
    const Rectangle panel{(kW - 900.0f) / 2.0f, 150.0f, 900.0f, 780.0f};
    DrawRectangleRec(panel, Color{35, 24, 14, 245});
    DrawRectangleLinesEx(panel, 4.0f, GOLD);

    DrawCentered(victory ? "VICTORY!" : "GAME OVER", kW / 2.0f, 180.0f, 90,
                 victory ? GOLD : Color{235, 85, 85, 255});
    DrawCentered(victory ? "You defended the kingdom!" : "The kingdom has fallen...",
                 kW / 2.0f, 285.0f, 34, RAYWHITE);

    const std::string l1 = "Player: " + m_menu.GetUsername();
    const std::string l2 = std::string("Map: ") + ToString(m_map);
    const std::string l3 = victory ? "Completed waves: " + std::to_string(TotalWaves)
                                   : "Final wave reached: " + std::to_string(m_waves.CurrentWave());
    const std::string l4 = "Enemies defeated: " + std::to_string(m_enemiesDefeated);
    const std::string l5 = "Remaining coins: " + std::to_string(m_coins);
    const std::array<const std::string*, 5> lines = {&l1, &l2, &l3, &l4, &l5};
    float y = 350.0f;
    for (const std::string* line : lines) {
        DrawCentered(line->c_str(), kW / 2.0f, y, 36, RAYWHITE);
        y += 50.0f;
    }

    m_resultPrimary.Draw();
    m_resultMenu.Draw();
    m_resultExit.Draw();
}

void Game::DrawDebugOverlay() const {
    const GameMap& map = CurrentMap();

    const std::vector<WaypointPath>& paths = GetPaths(m_map);
    for (std::size_t p = 0; p < paths.size(); ++p) {
        const WaypointPath& path = paths[p];
        for (std::size_t i = 0; i < path.size(); ++i) {
            const Vector2 s = map.ToScreen(path[i]);
            if (i > 0) DrawLineEx(map.ToScreen(path[i - 1]), s, 3.0f, SKYBLUE);
            DrawCircleV(s, 5.0f, SKYBLUE);
        }
        if (!path.empty()) {
            const Vector2 e = map.ToScreen(path.front());
            Ui::Text(TextFormat("Entrance %d", static_cast<int>(p) + 1),
                     static_cast<int>(e.x) + 20, static_cast<int>(e.y) - 40, 28, SKYBLUE);
        }
    }

    for (const Vector2& slot : GetTowerSlots(m_map)) {
        const Vector2 s = map.ToScreen(slot);
        DrawCircleLines(static_cast<int>(s.x), static_cast<int>(s.y), 26.0f, YELLOW);
        DrawCircleV(s, 4.0f, YELLOW);
    }

    for (std::size_t i = 0; i < m_debugPoints.size(); ++i) {
        const Vector2 s = map.ToScreen(m_debugPoints[i]);
        if (i > 0) DrawLineEx(map.ToScreen(m_debugPoints[i - 1]), s, 3.0f, ORANGE);
        DrawCircleV(s, 7.0f, RED);
        Ui::Text(TextFormat("%d: (%d, %d)", static_cast<int>(i) + 1,
                            static_cast<int>(m_debugPoints[i].x), static_cast<int>(m_debugPoints[i].y)),
                 static_cast<int>(s.x) + 12, static_cast<int>(s.y) - 14, 24, YELLOW);
    }

    const Vector2 m = map.ToMap(GetMousePosition());
    DrawRectangle(20, Config::HudHeight + 15, 700, 190, Color{0, 0, 0, 190});
    Ui::Text(TextFormat("Mouse (map coords): %d, %d", static_cast<int>(m.x), static_cast<int>(m.y)),
             34, Config::HudHeight + 25, 32, YELLOW);
    Ui::Text("Click: add point    Backspace: undo", 34, Config::HudHeight + 75, 26, RAYWHITE);
    Ui::Text("Cyan = path   Yellow = slots   White = range", 34, Config::HudHeight + 112, 26, SKYBLUE);
    Ui::Text("SPACE: spawn a test enemy", 34, Config::HudHeight + 149, 26, RAYWHITE);
}