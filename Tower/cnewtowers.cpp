#include <memory>
#include "cnewtowers.h"
#include "carchertower.h"
#include "ccannontower.h"
#include "armstowers.h"
#include "cgame.h"
#include "SoundManager.h"
#include "ui.h"
#include <cmath>
static const float DEG = 180 / 3.14159265f;

void cicetower::fireBullet(std::vector<cbullet>& b, cenemy* t) {
    const auto& d = _currentLevelData;
    b.emplace_back(d.bulletTexturePath, cpoint(muzzle()), t->bodyCentre() - muzzle(), d.bulletSpeed, damage(),
                   t->getId(), d.splashRadius);
    b.back().kind = cbullet::ICE;
    b.back().origin = getPosition();
    b.back().slowK = d.slowK;
    b.back().slowT = d.slowT;
    _gameInstance->fx.iceTrail(muzzle());
    SoundManager::playSoundEffect("assets/new/sfx_ice.wav", 60);
}

void cteslatower::fireBullet(std::vector<cbullet>&, cenemy* t) {
    const auto& d = _currentLevelData;
    _gameInstance->zapChain(muzzle(), getPosition(), t, damage(), d.count, _level);
    SoundManager::playSoundEffect("assets/new/sfx_zap.wav", 55);
}

void cballistatower::update(sf::Time dt, std::vector<cenemy>& e, std::vector<cbullet>& b) {
    cbasictower::update(dt, e, b);
    recoil = std::max(0.f, recoil - dt.asSeconds() * 3.2f);
    if (stun > 0) {
        return;
    }
    for (auto& q : e) {
        if (q.getId() == _targetID) {
            const sf::Vector2f v = q.bodyCentre() - muzzle();
            float want = std::atan2(v.y, v.x) * DEG, df = std::remainder(want - angle, 360.f),
                  mx = 420 * dt.asSeconds();
            angle += std::max(-mx, std::min(mx, df));
            break;
        }
    }
}

void cballistatower::fireBullet(std::vector<cbullet>& b, cenemy* t) {
    const auto& d = _currentLevelData;
    const sf::Vector2f v = t->bodyCentre() - muzzle();
    angle = std::atan2(v.y, v.x) * DEG;
    recoil = 1;
    b.emplace_back(d.bulletTexturePath, cpoint(muzzle()), v, d.bulletSpeed, damage(), -1, 0.f);
    b.back().kind = cbullet::BOLT;
    b.back().origin = getPosition();
    b.back().pierce = d.count;
    const float l = std::max(1.f, std::hypot(v.x, v.y));
    _gameInstance->fx.splinters(muzzle(), -v / l);
    SoundManager::playSoundEffect("assets/new/sfx_bolt.wav", 70);
}

void cballistatower::render(sf::RenderTarget& t) {
    cbasictower::render(t);
    if (_currentState == CONSTRUCTING || _currentState == UPGRADING || _currentState == SELLING) {
        return;
    }
    sf::Sprite s(ui::tex(cgame::towerInfo(_typeId).head + std::to_string(_level) + ".png"));
    s.setTextureRect({ headFrame() * 72, 0, 72, 72 });
    s.setOrigin(30 + recoil * 7, 36);
    s.setPosition(muzzle());
    s.setRotation(angle);
    if (std::cos(angle / DEG) < 0) {
        s.setScale(1, -1);
    }
    if (stun > 0) {
        s.setColor(sf::Color(150, 170, 120));
    }
    t.draw(s);
}

std::unique_ptr<cbasictower> makeTower(cgame* g, const std::string& ty, const TowerLevelData& d, const cpoint& p,
                                       int id) {
    if (ty == "IceTower") {
        return std::make_unique<cicetower>(g, d, p, id);
    }
    if (ty == "TeslaTower") {
        return std::make_unique<cteslatower>(g, d, p, id);
    }
    if (ty == "BallistaTower") {
        return std::make_unique<cballistatower>(g, d, p, id);
    }
    if (ty == "GatlingTower") {
        return std::make_unique<cgatlingtower>(g, d, p, id);
    }
    if (ty == "MortarTower") {
        return std::make_unique<cmortartower>(g, d, p, id);
    }
    if (ty == "SamTower") {
        return std::make_unique<csamtower>(g, d, p, id);
    }
    if (ty == "MineTower") {
        return std::make_unique<cminetower>(g, d, p, id);
    }
    if (ty == "SpeakerTower") {
        return std::make_unique<cspeakertower>(g, d, p, id);
    }
    if (ty == "CannonTower") {
        return std::make_unique<ccannontower>(g, d, p, id);
    }
    return std::make_unique<carchertower>(g, d, p, id);
}
