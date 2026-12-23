#pragma once
#include "Menu.h"
#include <filesystem>
class cgame;
// Thu muc co assets/: thu muc lam viec, thu muc chua exe, roi Tower/ cua repo (exe nam trong build/ hay x64/Release/).
// Rong = khong thay.
std::filesystem::path findRoot(const std::filesystem::path& cwd, const std::filesystem::path& exeDir);
std::vector<MapInfo> loadMapInfos(const std::string& indexPath);
void runApp(sf::RenderWindow& window, const std::vector<MapInfo>& maps, cgame& game,
            const std::string& saveFile = "data/savegame.txt", const std::string& scoreFile = "data/leaderboards.txt");
