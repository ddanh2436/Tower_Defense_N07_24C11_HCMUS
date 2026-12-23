#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include <vector>
#include <Windows.h>
#include "app.h"
#include "cgame.h"
#include "GameView.h"
#include "SoundManager.h"

#pragma comment(lib, "user32.lib")

int main() {
    SoundManager::initialize();
    for (const char* p :
         { "assets/tower_shoot.ogg", "assets/tower_place.ogg", "assets/tower_upgrade.ogg", "assets/tower_sell.ogg",
           "assets/menu_click.ogg", "assets/life_lost.ogg", "assets/enemy_explode.ogg", "assets/new/sfx_bell.wav",
           "assets/new/sfx_ice.wav", "assets/new/sfx_zap.wav", "assets/new/sfx_bolt.wav", "assets/new/sfx_clang.wav",
           "assets/new/sfx_boom.wav" }) {
        SoundManager::loadSoundEffect(p, p);
    }
    progress().load();
    const std::vector<MapInfo> maps = loadMapInfos("data/maps_index.txt");
    if (maps.empty()) {
        MessageBoxW(NULL, L"Không đọc được 'data/maps_index.txt'.", L"Hồi Chuông", MB_OK | MB_ICONERROR);
        return -1;
    }
    sf::VideoMode mode = sf::VideoMode::getDesktopMode();
    if (!mode.isValid()) {
        mode = sf::VideoMode(1024, 768);
    }
    sf::RenderWindow window(mode, sf::String(L"Hồi Chuông"), sf::Style::Fullscreen);
    window.setFramerateLimit(60);
    applyLetterboxView(window);
    auto game = std::make_unique<cgame>();
    runApp(window, maps, *game);
    return 0;
}
