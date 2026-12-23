#pragma once
// Tien trinh ngoai tran: sao, vuong mien, manh dong, nang cap, quai da gap. Luu o data/progress.txt.
#include <map>
#include <set>
#include <string>

enum Up { UP_GOLD, UP_LIVES, UP_SELL, UP_BACK, UP_RADIUS, UP_AM, UP_FIRE, UP_EARLY, UP_COUNT };

// Che do choi. So thu tu duoc ghi vao ban luu va bang diem: chi them vao cuoi.
enum Mode { CAMPAIGN, ENDLESS, HARD, MODE_COUNT };

extern const char* const MODE_NAME[MODE_COUNT];

struct UpInfo {
    const char* name;
    const char* desc;
    int icon;
    int v[4]; // gia tri o bac 0..3
};

extern const UpInfo UPS[UP_COUNT];
extern const int UP_COST[3];

// Ghi an toan: doi ten tep tam (da ghi xong, written) thanh tep that. Hong giua chung thi tep cu con nguyen.
bool replaceFile(const std::string& tmp, const std::string& file, bool written);

struct Progress {
    int shards = 0;
    int up[UP_COUNT] = {};
    std::map<std::string, int> stars, best; // sao tung map, dot vo tan xa nhat
    std::set<int> seen;
    std::set<std::string> crowns; // map da thang o Thu thach
    bool reduceFx = false, soundOn = true, musicOn = true;
    int volume = 50;

    int val(int u) const { return UPS[u].v[up[u]]; }

    bool canBuy(int u) const { return up[u] < 3 && shards >= UP_COST[up[u]]; }

    void buy(int u) {
        if (canBuy(u)) {
            shards -= UP_COST[up[u]++];
            save();
        }
    }

    void refund() {
        for (int& l : up) {
            while (l > 0) {
                shards += UP_COST[--l];
            }
        }
        save();
    }

    int spent() const {
        int s = 0;
        for (int l : up) {
            for (int i = 0; i < l; ++i) {
                s += UP_COST[i];
            }
        }
        return s;
    }

    // Thu thach cua mot map mo khi map do du 3 sao o Chien dich.
    bool hardOpen(const std::string& map) const { return stars.count(map) && stars.at(map) >= 3; }

    int reward(const std::string& map, int newStars); // tra ve so manh vua nhan
    int rewardHard(const std::string& map);           // thang Thu thach: khong dung toi sao
    void load();
    void keepSound();        // ghi lai am thanh dang chinh o SoundManager
    void applySound() const; // va dat lai luc mo game
    void save() const;
    std::string file = "data/progress.txt";
};

// Tien trinh dang dung. main() goi load() mot lan; harness thi khong, nen khong dung toi tep that cua nguoi choi.
Progress& progress();
