#pragma once
// Ba tru moi. Khung va hoat anh dung chung cbasictower; moi lop chi doi cach ban va phan ve them.
#include <memory>
#include "cbasictower.h"

struct cicetower : cbasictower {
    cicetower(cgame* g, const TowerLevelData& d, const cpoint& p, int id) : cbasictower(g, "IceTower", d, p, id) {}

    void fireBullet(std::vector<cbullet>& b, cenemy* t) override;
};

struct cteslatower : cbasictower {
    cteslatower(cgame* g, const TowerLevelData& d, const cpoint& p, int id) : cbasictower(g, "TeslaTower", d, p, id) {}

    void fireBullet(std::vector<cbullet>& b, cenemy* t) override;
};

struct cballistatower : cbasictower {
    float angle = 0, recoil = 0;

    cballistatower(cgame* g, const TowerLevelData& d, const cpoint& p, int id, const char* type = "BallistaTower")
        : cbasictower(g, type, d, p, id) {}

    void update(sf::Time dt, std::vector<cenemy>& e, std::vector<cbullet>& b) override;
    void fireBullet(std::vector<cbullet>& b, cenemy* t) override;
    void render(sf::RenderTarget& t) override;

    virtual int headFrame() const { return recoil > .35f; }
};

std::unique_ptr<cbasictower> makeTower(cgame* g, const std::string& type, const TowerLevelData& d, const cpoint& p,
                                       int id);
