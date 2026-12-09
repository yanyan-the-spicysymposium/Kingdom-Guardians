#pragma once
#include "../chaetcodes/cheat.hpp"
#include "AudioManager.hpp"
#include "Button.hpp"
#include "Enemy.hpp"
#include "Fonts.hpp"
#include "GameMap.hpp"
#include "GameState.hpp"
#include "MainMenu.hpp"
#include "MapAssets.hpp"
#include "Projectile.hpp"
#include "TowerManager.hpp"
#include "WaveManager.hpp"
#include <cstddef>
#include <string>
#include <vector>


struct WindowGuard {
    WindowGuard(int width, int height, const char* title);
    ~WindowGuard();
    WindowGuard(const WindowGuard&) = delete;
    WindowGuard& operator=(const WindowGuard&) = delete;
};

// What the pause screen is showing, and what the player is being asked to confirm
enum class PauseView { MENU, CONFIRM };
enum class PendingAction { NONE, RESTART, MAIN_MENU, EXIT };

class Game {
public:
    Game();
    void Run();

private:
    void Update(float dt);
    void UpdatePlaying(float dt);
    void UpdateBattle(float dt);
    void UpdateBuilding();
    void UpdateResults();
    void UpdatePaused();
    void UpdateDebugTools();
    void SyncMusic();
    void StartGame(MapType map);
    void OpenPause();
    void TryStartWave();
    void SpawnTestEnemies();
    void TryBuy(int line);
    void TryUpgrade();
    void ShowMessage(const std::string& text, bool good);

    void Draw() const;
    void DrawPlaying() const;
    void DrawShop() const;
    void DrawTowerPanel() const;
    void DrawMessage() const;
    void DrawBossBanner() const;
    void DrawBossHealthBar() const;
    void DrawHud() const;
    void DrawResults() const;
    void DrawPaused() const;
    void DrawDebugOverlay() const;

    Rectangle ShopPanelRect() const;
    Rectangle ShopCardRect(int index) const;
    Rectangle TowerPanelRect() const;
    Rectangle UpgradeButtonRect() const;

    const GameMap& CurrentMap() const { return m_maps[static_cast<std::size_t>(m_map)]; }

   
    WindowGuard          m_window;
    UiFont               m_font{"assets/fonts/game.ttf"};
    AudioManager         m_audio;      // audio device, music and sound effects
    MainMenu             m_menu;
    std::vector<GameMap> m_maps;       // all three maps, loaded ONCE at startup
    MapAssets            m_assets;     // all enemy, tower and bullet textures, loaded ONCE
    CheatSystem          m_cheats;
    GameState            m_state = GameState::MAIN_MENU;
    MapType              m_map   = MapType::FOREST;
    bool                 m_shouldQuit = false;

    
    Button               m_startWaveButton;
    Button               m_pauseButton;
    Button               m_resultPrimary;   // Restart / Play Again
    Button               m_resultMenu;
    Button               m_resultExit;
    Button               m_pauseResume;
    Button               m_pauseRestart;
    Button               m_pauseMenu;
    Button               m_pauseExit;
    Button               m_confirmYes;
    Button               m_confirmNo;

    // Pause state
    PauseView            m_pauseView = PauseView::MENU;
    PendingAction        m_pending   = PendingAction::NONE;

    // Gameplay session
    std::vector<Enemy>   m_enemies;
    TowerManager         m_towers;
    ProjectileManager    m_projectiles;
    WaveManager          m_waves;
    int                  m_coins           = 0;
    int                  m_kingdomHealth   = 0;
    int                  m_enemiesDefeated = 0;
    int                  m_nextEnemyId     = 0;
    int                  m_hoveredSlot  = -1;    
    int                  m_selectedSlot = -1;    
    int                  m_selectedTower = -1;  
    bool                 m_upgradeHovered = false;
    int                  m_hoveredCard  = -1;    
    int                  m_testKind     = 0;     
    std::string          m_message;
    float                m_messageTimer = 0.0f;
    bool                 m_messageGood  = true;

    
    float                m_bossBannerTimer = 0.0f;   
    int                  m_bossBannerWave  = 0;
    BossType             m_bossBarType = BossType::NONE;
    float                m_bossBarHealth = 0.0f;
    float                m_bossBarMaxHealth = 0.0f;
    float                m_bossBarDisplayedHealth = 0.0f;

    // Debug tool (F1)
    bool                 m_debugOverlay = false;
    std::vector<Vector2> m_debugPoints;
};