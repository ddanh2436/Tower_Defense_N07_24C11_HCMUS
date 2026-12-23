#pragma once
#ifndef CBASICTOWER_H
#define CBASICTOWER_H

#include "cpoint.h"
#include "cbullet.h"
#include "cenemy.h"
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

class cgame; // Forward declaration

struct TowerLevelData {
    int level = 0;
    int cost = 0;
    sf::Vector2i frameSize = { 0, 0 };
    int frameOffsetY = 0;
    std::string build_texturePath;
    int build_startFrame = 0; // Initialize startFrame to 0
    int build_numFrames = 0;
    float build_animationSpeed = 0.0f;
    std::string attack_texturePath;
    int attack_startFrame = 0; 
    int attack_numFrames = 0;
    float attack_animationSpeed = 0.0f;
    std::string idle_texturePath;
    int idle_startFrame = 0;
    int idle_numFrames = 0;
    float idle_animationSpeed = 0.0f;
    float range = 0.0f;
    float fireRate = 0.0f;
    int damage = 0;
    float bulletSpeed = 0.0f;
    std::string bulletTexturePath;
    float splashRadius = 0.0f; // > 0 makes the shot damage everything in a blast radius.
    float slowK = 0.0f, slowT = 0.0f; // Bang: ti le lam cham, so giay
    int count = 0;                    // Set: so lan nhay; No: so quai xuyen
    float muzzleY = -30.0f;           // diem ban so voi tam o
    float minRange = 0.0f;            // Coi: khong ban duoc gan hon khoang nay
};

struct Harness;
class cbasictower {
    friend struct ::Harness;

public:
    enum State {
        CONSTRUCTING,
        IDLE,
        ATTACKING,
        SELLING,
        UPGRADING
    };

    virtual ~cbasictower() = default;

    virtual void update(sf::Time deltaTime, std::vector<cenemy>& enemies, std::vector<cbullet>& gameBullets);
    virtual void render(sf::RenderTarget& window);

    enum Aim { FIRST, LAST, STRONG, CLOSE, AIM_COUNT };

    int aim = FIRST;
    float harm = 1;

    int damage() const { return int(_currentLevelData.damage * harm + .5f); } // Hoa am

    float stun = 0, haste = 0, rangeK = 1; // bi dam dat / duoc Ngan Dai / su kien suong

    float range() const { return _currentLevelData.range * rangeK; }

    sf::Vector2f muzzle() const { return _position.toVector2f() + sf::Vector2f(0, _currentLevelData.muzzleY); }

    virtual bool hitsAir() const;
    // Public getters and setters
    const TowerLevelData& getCurrentLevelData() const { return _currentLevelData; }
    sf::Vector2f getPosition() const;
    sf::FloatRect getGlobalBounds() const;
    int getLevel() const { return _level; }
    std::string getTypeId() const { return _typeId; }
    int getId() const { return _id; }
    bool isPendingRemoval() const;
    bool isBusy() const;
    State getCurrentState() const;
    bool canUpgrade() const;
    int getUpgradeCost() const;
    int getSellValue() const;

    // Public actions
    void upgrade();
    void sell();
    // Restores the accumulated build+upgrade spend when a tower is rebuilt
    // from a save file, so its sell value matches what the player paid.
    void restoreInvestment(int totalCost) { _totalCostInvested = totalCost; }

    int invested() const { return _totalCostInvested; }
    // Cho ban luu: tru vua bam ban thi da nhan vang, tru vua bam nang cap thi da tra vang.
    bool isSold() const { return _currentState == State::SELLING; }
    int paidLevel() const { return _pendingUpgradeData ? _pendingUpgradeData->level : _level; }

protected:
    cbasictower(cgame* game, const std::string& typeId, const TowerLevelData& initialLevelData, const cpoint& position,
                int id);

    virtual void fireBullet(std::vector<cbullet>& gameBullets, cenemy* target);

    void setAnimation(const TowerLevelData& levelData);
    virtual int findTarget(std::vector<cenemy>& enemies);

    virtual float cooldown() const { return _currentLevelData.fireRate; }

    bool _airOnly = false;
    bool _carry = false; // giu phan le cua nhip ban, de sung lien thanh ban deu o moi tan so man hinh

    // Member variables
    int _id;
    sf::Sprite _sprite;
    cpoint _position;
    sf::Time _fireCooldown;
    State _currentState;
    int _level;
    std::string _typeId;
    int _targetID;
    TowerLevelData _currentLevelData;
    cgame* _gameInstance;
    int _totalCostInvested;
    sf::Time _effectTimer;
    sf::Time _effectDuration;
    bool _isPendingRemoval;
    const TowerLevelData* _pendingUpgradeData;

private:
    void updateAnimation(sf::Time deltaTime);

    // Animation variables
    int _currentFrame;
    int _animationStartFrame;
    int _numFramesInLoop;
    sf::Time _timePerFrame;
    sf::Time _elapsedTime;
};

#endif // CBASICTOWER_H