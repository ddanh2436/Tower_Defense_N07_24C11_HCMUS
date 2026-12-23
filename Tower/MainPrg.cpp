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
    wchar_t exe[MAX_PATH] = L"";
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    const auto root = findRoot(std::filesystem::current_path(), std::filesystem::path(exe).parent_path());
    if (!root.empty()) {
        std::filesystem::current_path(root);
    }
    if (root.empty() || ui::font().getInfo().family.empty()) {
        MessageBoxW(NULL,
                    L"Thiếu thư mục 'assets', hoặc tệp 'assets/VT323-Regular.ttf' bị thiếu hay hỏng.\n\n"
                    L"Hãy đặt thư mục 'assets' và 'data' cạnh Tower.exe, hoặc chạy game từ thư mục 'Tower'.",
                    L"Hồi Chuông", MB_OK | MB_ICONERROR);
        return 1;
    }
    SoundManager::initialize();
    for (const char* p :
         { "assets/tower_shoot.ogg", "assets/tower_place.ogg", "assets/tower_sell.ogg",
           "assets/menu_click.ogg", "assets/life_lost.ogg", "assets/enemy_explode.ogg", "assets/new/sfx_bell.wav",
           "assets/new/sfx_ice.wav", "assets/new/sfx_zap.wav", "assets/new/sfx_bolt.wav", "assets/new/sfx_clang.wav",
           "assets/new/sfx_boom.wav", "assets/new/sfx_up2.wav", "assets/new/sfx_up3.wav", "assets/new/sfx_deny.wav",
           "assets/new/sfx_gun.wav", "assets/new/sfx_mortar.wav", "assets/new/sfx_missile.wav",
           "assets/new/sfx_blast.wav", "assets/new/sfx_echo.wav", "assets/new/sfx_lock.wav" }) {
        SoundManager::loadSoundEffect(p, p);
    }
    progress().load();
    progress().applySound();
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
    window.setVerticalSyncEnabled(true); // chạy theo tần số màn hình (60, 144 Hz...)
    window.setFramerateLimit(240);       // chặn trên khi driver tắt vsync, để không ngốn máy
    applyLetterboxView(window);
    auto game = std::make_unique<cgame>();
    runApp(window, maps, *game);
    return 0;
}
