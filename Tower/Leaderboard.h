#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include <string>
#include <vector>


struct ScoreEntry {
    std::string playerName;
    long score = 0; 
    int enemiesDefeated = 0;
    float timeTaken = 0.0f;
    int mode = 0; // enum Mode

    ScoreEntry() = default;

    ScoreEntry(const std::string& name, long s, int enemies, float time, int m = 0)
        : playerName(name), score(s), enemiesDefeated(enemies), timeTaken(time), mode(m) {}
};

class Leaderboard {
public:
    explicit Leaderboard(const std::string& file = "data/leaderboards.txt");
    void addScore(const std::string& playerName, long score, int enemies, float time, int mode = 0);
    void loadFromFile(const std::string& filename);
    void saveToFile(const std::string& filename) const;
    const std::vector<ScoreEntry>& getScores() const;

private:
    std::vector<ScoreEntry> _scores;
    std::string _file;
    const size_t _maxEntries = 10; 
    void sortScores(); 
};

#endif // LEADERBOARD_H