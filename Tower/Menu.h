#pragma once
#ifndef MENU_H
#define MENU_H

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "Leaderboard.h"

enum class GameState {
    ShowingMenu,
    ShowingMapSelection,
    ShowingLeaderboard,
    ShowingAboutUs,
    Playing,
    SettingsScreen,
    Exiting,
    Paused,
    Restarting,
    GoToNextLevel,
    ConfirmExit,
    LoadingGame,
    ExitWithSave,
    ShowingShop,
    ShowingBook
};

struct MapInfo {
    std::string id;
    std::string name;
    std::string dataFile;
};

GameState showMenu(sf::RenderWindow& window, const std::string& save);
class cgame;
std::string showMapSelectionScreen(sf::RenderWindow& window, const std::vector<MapInfo>& maps, const cgame& game,
                                   int& mode);
GameState showShop(sf::RenderWindow& window);
GameState showBook(sf::RenderWindow& window, const cgame& game);
int showFinish(sf::RenderWindow& window, cgame& game, int shards); // 1 man ke, 2 choi lai, 3 menu, 4 lo duc
GameState showLeaderboardScreen(sf::RenderWindow& window, Leaderboard& leaderboard);
std::string showNameInput(sf::RenderWindow& window, cgame& game);
GameState showSettingsScreen(sf::RenderWindow& window);
GameState showPauseMenu(sf::RenderWindow& window, int mode);
GameState showConfirmExitScreen(sf::RenderWindow& window);
GameState showAboutUsScreen(sf::RenderWindow& window);


#endif // MENU_H