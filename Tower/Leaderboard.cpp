#include "Leaderboard.h"
#include "meta.h"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <sstream>

Leaderboard::Leaderboard(const std::string& file) : _file(file) {
    loadFromFile(_file);
}

void Leaderboard::addScore(const std::string& playerName, long score, int enemies, float time, int mode) {
    _scores.push_back({ playerName, score, enemies, time, mode });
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

    // Doc tung dong: dong hong chi mat chinh no, khong keo mat cac dong sau.
    for (std::string line; std::getline(file, line);) {
        std::stringstream s(line);
        if (!(s >> score >> enemies >> time)) {
            continue;
        }
        name.clear();
        std::getline(s, name);
        if (!name.empty() && name[0] == ' ') {
            name.erase(0, 1);
        }

        // Che do khac Chien dich ghi sau ten, cach mot dau tab (o nhap ten khong go duoc tab). Tep cu khong co.
        int mode = CAMPAIGN;
        const size_t tab = name.find('\t');
        if (tab != std::string::npos) {
            std::stringstream(name.substr(tab)) >> mode;
            mode = mode > CAMPAIGN && mode < MODE_COUNT ? mode : CAMPAIGN;
            name.erase(tab);
        }
        _scores.push_back({ name, score, enemies, time, mode });
    }

    sortScores();
}

void Leaderboard::saveToFile(const std::string& filename) const {
    const std::string tmp = filename + ".tmp";
    std::ofstream file(tmp);
    for (const auto& entry : _scores) {
        file << entry.score << " " << entry.enemiesDefeated << " " << entry.timeTaken << " " << entry.playerName;
        if (entry.mode != CAMPAIGN) {
            file << '\t' << entry.mode;
        }
        file << '\n';
    }
    file.close();
    replaceFile(tmp, filename, bool(file));
}

const std::vector<ScoreEntry>& Leaderboard::getScores() const {
    return _scores;
}

void Leaderboard::sortScores() {
    std::sort(_scores.begin(), _scores.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
        return a.score > b.score;
        });
}

