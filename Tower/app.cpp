// Vong lap cua ca game, tach khoi main() de harness chay dung ma that bang cua so an.
#include "app.h"
#include "cgame.h"
#include "GameView.h"
#include "Leaderboard.h"
#include "screens.h"
#include "SoundManager.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>

static const std::string MENU_MUSIC_PATH = "assets/menu_music.ogg", GAME_MUSIC_PATH = "assets/game_music.ogg";

std::filesystem::path findRoot(const std::filesystem::path& cwd, const std::filesystem::path& exeDir) {
    std::error_code ec;
    for (const auto& d : { cwd, exeDir, exeDir / "../Tower", exeDir / "../../Tower" }) {
        if (std::filesystem::exists(d / "assets/VT323-Regular.ttf", ec)) {
            return d;
        }
    }
    return {};
}

std::vector<MapInfo> loadMapInfos(const std::string& indexPath) {
    std::vector<MapInfo> maps;
    std::ifstream file(indexPath);
    if (!file.is_open()) {
        std::cerr << "Fatal Error: Could not open maps_index.txt at path: " << indexPath << std::endl;
        return maps;
    }
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::stringstream ss(line);
        std::string id, name, dataFile;
        if (std::getline(ss, id, ',') && std::getline(ss, name, ',') && std::getline(ss, dataFile, ',')) {
            id.erase(id.find_last_not_of(" \n\r\t") + 1);
            name.erase(0, name.find_first_not_of(" \n\r\t"));
            name.erase(name.find_last_not_of(" \n\r\t") + 1);
            dataFile.erase(0, dataFile.find_first_not_of(" \n\r\t"));
            dataFile.erase(dataFile.find_last_not_of(" \n\r\t") + 1);
            if (!id.empty() && !name.empty() && !dataFile.empty()) {
                maps.push_back({ id, name, dataFile });
            }
        }
    }
    file.close();
    return maps;
}

static GameState runGame(sf::RenderWindow& window, cgame& game, Leaderboard& leaderboard, const std::string& saveFile) {
    sf::Clock clock;
    SoundManager::stopBackgroundMusic();
    if (SoundManager::getGameMusicState()) {
        SoundManager::playBackgroundMusic(GAME_MUSIC_PATH, 70.f);
    }
    bool closing = false;
    while (window.isOpen()) {
        window.setKeyRepeatEnabled(false); // giu phim Q khong go chuong lien tay; scr::run bat lai cho o nhap ten
        const sf::Time dt = clock.restart();
        sf::Event e;
        SoundManager::update();
        if (scr::onFrame) {
            scr::onFrame("play", window);
        }
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Resized) {
                applyLetterboxView(window);
            }
            if (e.type == sf::Event::Closed) {
                closing = true;
            }
            if (e.type == sf::Event::LostFocus && game.getWave() > 0) {
                game.setPaused(true); // Alt+Tab thi tu tam dung
            }
            // ESC huy viec dang lam truoc; chi mo tam dung khi khong con gi de huy.
            if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) {
                if (!game.cancelPendingAction()) {
                    game.setPaused(true);
                }
                continue;
            }
            game.handleInput(e, window);
            if (e.type == sf::Event::MouseButtonPressed) {
                break; // HUD xu ly cu bam o lan ve ke tiep: moi khung mot cu
            }
        }
        game.update(dt);
        window.clear();
        game.render(window);
        if (game.isGameOver()) {
            window.display();
            const int shards = game.settle();
            if (closing) {
                return GameState::Exiting;
            }
            if (game.hasWon()) {
                SoundManager::playVictoryMusic();
                leaderboard.addScore(showNameInput(window, game), game.calculateScore(), game.getEnemiesDefeated(),
                                     game.getLevelTime().asSeconds(), game.mode());
            }
            for (;;) {
                const int r = showFinish(window, game, shards);
                if (r == 4) {
                    if (showShop(window) == GameState::Exiting) {
                        return GameState::Exiting;
                    }
                    continue;
                }
                return r == 1   ? GameState::GoToNextLevel
                       : r == 2 ? GameState::Restarting
                       : r == 3 ? GameState::ShowingMenu
                                : GameState::Exiting;
            }
        }
        if (game.isPaused() || closing) {
            SoundManager::pauseBackgroundMusic();
            GameState r = closing ? GameState::ConfirmExit : showPauseMenu(window, game.mode());
            if (r == GameState::Restarting) {
                game.setPaused(false);
                return r;
            }
            if (r == GameState::ConfirmExit) {
                window.clear();
                game.render(window);
                r = showConfirmExitScreen(window);
                if (r == GameState::ExitWithSave && !game.saveGame(saveFile)) {
                    game.saveFailed(); // o lai tran, khong lam mat van dang choi
                    r = GameState::Playing;
                }
                if (r != GameState::Playing) {
                    game.setPaused(false);
                    return closing ? GameState::Exiting : GameState::ShowingMenu;
                }
            }
            closing = false;
            game.setPaused(false);
            SoundManager::resumeBackgroundMusic();
            clock.restart();
        }
        window.display();
    }
    return GameState::Exiting;
}

void runApp(sf::RenderWindow& window, const std::vector<MapInfo>& maps, cgame& game, const std::string& saveFile,
            const std::string& scoreFile) {
    Leaderboard leaderboard(scoreFile);
    GameState state = GameState::ShowingMenu;
    std::string mapId;
    int mode = CAMPAIGN;
    auto find = [&](const std::string& id) {
        return std::find_if(maps.begin(), maps.end(), [&](const MapInfo& m) { return m.id == id; });
    };
    auto open = [&](const std::string& id) {
        const auto it = find(id);
        if (it == maps.end()) {
            return false;
        }
        mapId = id;
        game.setMode(mode);
        game.loadMap(it->id, it->dataFile);
        return true;
    };
    while (state != GameState::Exiting && window.isOpen()) {
        SoundManager::update();
        if (state != GameState::Playing && state != GameState::LoadingGame && state != GameState::GoToNextLevel &&
            state != GameState::Restarting && SoundManager::getCurrentTrackPath() != MENU_MUSIC_PATH) {
            SoundManager::playBackgroundMusic(MENU_MUSIC_PATH, 50.f);
        }
        switch (state) {
        case GameState::ShowingMapSelection: {
            const std::string id = showMapSelectionScreen(window, maps, game, mode);
            mapId = id;
            state = !window.isOpen() ? GameState::Exiting : id.empty() ? GameState::ShowingMenu : GameState::Playing;
            break;
        }
        case GameState::GoToNextLevel: {
            auto it = find(mapId);
            if (it != maps.end() && ++it == maps.end()) {
                it = maps.begin();
            }
            mapId = it == maps.end() ? "" : it->id;
            if (mode == HARD && !progress().hardOpen(mapId)) {
                mode = CAMPAIGN;
            }
            state = GameState::Playing;
            break;
        }
        case GameState::Restarting:
        case GameState::Playing:
            state = open(mapId) ? runGame(window, game, leaderboard, saveFile) : GameState::ShowingMenu;
            break;
        case GameState::LoadingGame: {
            cgame::SaveInfo s;
            mode = CAMPAIGN;
            state = cgame::peekSave(saveFile, s) && open(s.map) && game.loadGame(saveFile)
                        ? (mode = game.mode(), runGame(window, game, leaderboard, saveFile))
                        : GameState::ShowingMenu;
            break;
        }
        case GameState::ShowingLeaderboard:
            state = showLeaderboardScreen(window, leaderboard);
            break;
        case GameState::ShowingAboutUs:
            state = showAboutUsScreen(window);
            break;
        case GameState::ShowingShop:
            state = showShop(window);
            break;
        case GameState::ShowingBook:
            state = showBook(window, game);
            break;
        case GameState::SettingsScreen:
            state = showSettingsScreen(window);
            break;
        default: {
            cgame::SaveInfo s;
            std::string label;
            if (cgame::peekSave(saveFile, s)) {
                const auto it = find(s.map);
                if (it != maps.end()) {
                    label = it->name + (s.mode == CAMPAIGN ? "" : std::string(", ") + MODE_NAME[s.mode]) + ", đợt " +
                            std::to_string(std::max(1, s.wave));
                }
            }
            state = showMenu(window, label);
        }
        }
    }
    SoundManager::stopBackgroundMusic();
}
