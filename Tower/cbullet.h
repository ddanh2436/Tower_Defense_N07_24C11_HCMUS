#pragma once
#ifndef CBULLET_H
#define CBULLET_H

#include "cpoint.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class cbullet {
private:
    sf::Sprite _sprite;
    bool _textureLoaded;

    cpoint _position;
    sf::Vector2f _velocity;
    float _speed;
    int _damage;
    bool _isActive;

    sf::Time _gracePeriod;
    sf::Time _timeToLive;   // Bullets used to fly forever once they missed.
    int _targetId;          // Enemy this shot is guided towards, -1 if none.
    float _splashRadius;    // 0 for single target, > 0 for area damage.

public:
    enum Kind { ARROW, SHELL, ICE, BOLT, MISSILE };

    Kind kind = ARROW;
    sf::Vector2f origin, last, trail; // trail: diem cuoi da ve vet
    int pierce = 0;
    std::vector<int> hits;
    float slowK = 0, slowT = 0;

    sf::Vector2f dir() const { return _speed > 0 ? _velocity / _speed : sf::Vector2f(1, 0); }
    cbullet(const std::string& texturePath, const cpoint& startPosition, const sf::Vector2f& targetDirection,
        float speed, int damage, int targetId = -1, float splashRadius = 0.f);

    void update(sf::Time deltaTime);
    void render(sf::RenderTarget& window);

    // Re-aims the shot at its target's current position. Called by the game
    // each frame while the target is still alive, so shots track a moving
    // enemy instead of sailing past where it used to be.
    void steerTowards(const sf::Vector2f& targetPosition, sf::Time deltaTime);

    bool isActive() const;
    void setActive(bool active);
    sf::Vector2f getPosition() const;
    int getDamage() const;
    int getTargetId() const;
    void setTarget(int id) { _targetId = id; }

    float getSplashRadius() const;
    sf::FloatRect getGlobalBounds() const;
    bool canCollide() const;
};

#endif // CBULLET_H
