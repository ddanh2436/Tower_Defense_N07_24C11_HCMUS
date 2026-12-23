#pragma once
#include "Menu.h"
class cgame;
std::vector<MapInfo> loadMapInfos(const std::string& indexPath);
void runApp(sf::RenderWindow& window, const std::vector<MapInfo>& maps, cgame& game,
            const std::string& saveFile = "data/savegame.txt", const std::string& scoreFile = "data/leaderboards.txt");
