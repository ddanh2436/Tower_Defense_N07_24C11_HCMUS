#pragma once
// Bo tru khi tai (map 7, 8). So lieu o cgame::setupArms(), cach ban o arms.cpp.
#include "cnewtowers.h"

// Sung Xoay: cang ban lau nong quay cang nhanh; doi muc tieu khong mat da, ngung ban thi cham dan.
struct cgatlingtower : cballistatower {
    static constexpr float SLOWEST = .36f, SPIN_UP = 1.5f, SPIN_DOWN = 1.2f;
    float spin = 0, turn = 0, quiet = 0;

    cgatlingtower(cgame* g, const TowerLevelData& d, const cpoint& p, int id)
        : cballistatower(g, d, p, id, "GatlingTower") {
        _carry = true;
    }

    float cooldown() const override { return SLOWEST + (_currentLevelData.fireRate - SLOWEST) * spin; }

    void update(sf::Time dt, std::vector<cenemy>& e, std::vector<cbullet>& b) override;
    void fireBullet(std::vector<cbullet>& b, cenemy* t) override;

    int headFrame() const override { return int(turn) % 2; }
};

struct cmortartower : cbasictower {
    static constexpr float FLIGHT = 1.2f;

    cmortartower(cgame* g, const TowerLevelData& d, const cpoint& p, int id) : cbasictower(g, "MortarTower", d, p, id) {}

    void fireBullet(std::vector<cbullet>& b, cenemy* t) override;
};

struct csamtower : cbasictower {
    int left = 0; // con bao nhieu qua trong loat
    float gap = 0;

    csamtower(cgame* g, const TowerLevelData& d, const cpoint& p, int id) : cbasictower(g, "SamTower", d, p, id) {}

    void update(sf::Time dt, std::vector<cenemy>& e, std::vector<cbullet>& b) override;
    void fireBullet(std::vector<cbullet>& b, cenemy* t) override;
    int findTarget(std::vector<cenemy>& e) override;
};

struct cminetower : cbasictower {
    float wait = 0;

    cminetower(cgame* g, const TowerLevelData& d, const cpoint& p, int id) : cbasictower(g, "MineTower", d, p, id) {}

    void update(sf::Time dt, std::vector<cenemy>& e, std::vector<cbullet>& b) override;

    int findTarget(std::vector<cenemy>&) override { return -1; }
};

struct cspeakertower : cbasictower {
    cspeakertower(cgame* g, const TowerLevelData& d, const cpoint& p, int id)
        : cbasictower(g, "SpeakerTower", d, p, id) {}

    int findTarget(std::vector<cenemy>&) override { return -1; }
};
