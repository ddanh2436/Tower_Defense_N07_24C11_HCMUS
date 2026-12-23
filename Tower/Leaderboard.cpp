#include "Leaderboard.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <sstream>

Leaderboard::Leaderboard(const std::string& file) : _file(file) {
    loadFromFile(_file);
}

void Leaderboard::addScore(const std::string& playerName, long score, int enemies, float time) {
    _scores.push_back({ playerName, score, enemies, time });
    sortScores();
    if (_scores.size() > _maxEntries) {
        _scores.resize(_maxEntries);
    }
    saveToFile(_file);
}

void Leaderboard::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cout << "Info: No leaderboard file found at '" << filename << "'. A new one will be created." << std::endl;
        return;
    }
    _scores.clear();

    std::string name;
    long score;
    int enemies;
    float time;

    while (file >> score >> enemies >> time) { 
        std::getline(file, name);
        if (!name.empty() && name[0] == ' ') {
            name.erase(0, 1);
        }

        _scores.push_back({ name, score, enemies, time });
    }

    sortScores();
}

void Leaderboard::saveToFile(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << std::endl;
        std::cerr << "FATAL ERROR: Could not open leaderboard file for writing at: " << filename << std::endl;
        std::cerr << "POSSIBLE FIX: Please create a folder named 'data' in your project's root directory." << std::endl;
        std::cerr << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n" << std::endl;
        return;
    }
    for (const auto& entry : _scores) {
        file << entry.score << " " << entry.enemiesDefeated << " " << entry.timeTaken << " " << entry.playerName
             << std::endl;
    }
    std::cout << "Leaderboard data successfully saved to " << filename << std::endl;
}

const std::vector<ScoreEntry>& Leaderboard::getScores() const {
    return _scores;
}

void Leaderboard::sortScores() {
    std::sort(_scores.begin(), _scores.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
        return a.score > b.score;
        });
}

