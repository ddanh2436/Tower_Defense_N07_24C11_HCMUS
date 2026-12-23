#include "cenemy.h"
#include "cgame.h"
#include <iostream>
#include <cmath>
#include <algorithm>

const float HEALTH_BAR_Y_OFFSET = 4.f;
int cenemy::_nextId = 0;

cenemy::cenemy(cgame* gameInstance, const EnemyType& type, int typeIndex, const std::vector<cpoint>& path)
    : _gameInstance(gameInstance),
    _path(path),
    _typeIndex(typeIndex),
    _speed(type.speed),
    _health(static_cast<float>(type.health)),
    _maxHealth(type.health),
    _moneyValue(type.moneyValue),
    _armour(type.armour),
    _livesCost(type.livesCost),
    _name(type.name),
    _isActive(true),
    _currentFrame(0),
    _elapsedTime(sf::Time::Zero),
    _currentPathIndex(0)
{
    _id = _nextId++;
    _armourBack = type.armourBack < 0 ? type.armour / 2 : type.armourBack;
    _kind = type.kind;
    _flying = type.flying;
    _bellProof = type.bellProof;
    _big = type.frameSize.x > 64;
    _mid = type.frameSize.x == 64;
    _bossy = type.boss && type.kind != EnemyType::PLAIN;
    _lane = type.lane * (_id % 2 ? 1.f : -1.f);
    float acc = 0;
    for (size_t i = 0; i < _path.size(); ++i) {
        if (i) {
            acc += std::hypot(_path[i].x - _path[i - 1].x, _path[i].y - _path[i - 1].y);
        }
        _cum.push_back(acc);
    }
    // The bar used to be a fixed 32px, so it was far too narrow on the big
    // enemies and overhung the small ones. Scale it with the sprite instead.
    const float barWidth = _big ? 84.f : _mid ? 56.f : 38.f;
    _healthBarBackground.setSize({ barWidth, 4.f });
    _healthBarBackground.setFillColor(sf::Color(50, 50, 50, 210));
    _healthBarBackground.setOutlineThickness(1.f);
    _healthBarBackground.setOutlineColor(sf::Color(20, 20, 20, 200));
    _healthBarBackground.setOrigin(_healthBarBackground.getSize().x / 2.f, _healthBarBackground.getSize().y / 2.f);
    _healthBarFill.setSize({ barWidth, 4.f });
    _healthBarFill.setFillColor(sf::Color::Green);
    _healthBarFill.setOrigin(0, _healthBarFill.getSize().y / 2.f);

    _sprite.setScale(type.scale, type.scale);

    std::vector<float> walkBobEffect = { 0.f, -5.f, -8.f, -5.f, 0.f, 2.f };
    if (type.machine) {
        walkBobEffect = { 0.f, 0.f, -1.f, 0.f, 0.f, 0.f };
    }
    std::vector<float> noBob = {};

    _animations[EnemyState::WALKING][MovementDirection::UP] = { "",  type.frameSize, type.frameCount, type.stride,
                                                                1.f, walkBobEffect };
    _animations[EnemyState::WALKING][MovementDirection::DOWN] = { "",  type.frameSize, type.frameCount, type.stride,
                                                                  1.f, walkBobEffect };
    _animations[EnemyState::WALKING][MovementDirection::SIDE] = { "",  type.frameSize, type.frameCount, type.stride,
                                                                  1.f, walkBobEffect };
    _animations[EnemyState::DYING][MovementDirection::UP] = { "",  type.frameSize, type.frameCount, type.stride,
                                                              1.f, noBob };
    _animations[EnemyState::DYING][MovementDirection::DOWN] = { "",  type.frameSize, type.frameCount, type.stride,
                                                                1.f, noBob };
    _animations[EnemyState::DYING][MovementDirection::SIDE] = { "",  type.frameSize, type.frameCount, type.stride,
                                                                1.f, noBob };

    for (auto const& [state, dirMap] : type.texturePaths) {
        for (auto const& [dir, texPath] : dirMap) {
            if (_animations.count(state) && _animations[state].count(dir)) {
                _animations[state][dir].texturePath = texPath;
            }
        }
    }

    if (!_path.empty()) {
        _currentPosition = _path[0];
        _sprite.setPosition(_currentPosition.toVector2f());
        _currentPathIndex = 1;
        _targetPosition = (_currentPathIndex < _path.size()) ? _path[_currentPathIndex] : _path[0];
    }
    else {
        _isActive = false;
    }

    _currentState = EnemyState::WALKING;
    sf::Vector2f directionVec = _targetPosition.toVector2f() - _currentPosition.toVector2f();
    _currentDirection = (std::abs(directionVec.y) > std::abs(directionVec.x))
                            ? ((directionVec.y < 0) ? MovementDirection::UP : MovementDirection::DOWN)
                            : MovementDirection::SIDE;
    setAnimation(_currentState, _currentDirection);
    applyDirectionalFlip(directionVec);
}

// =========================================================================
// HÀM TAKE DAMAGE ĐÃ ĐƯỢC VIẾT LẠI HOÀN TOÀN ĐỂ SỬA LỖI
// =========================================================================
bool cenemy::takeDamage(int damage, bool ignoreArmour) {
    if (!isAlive()) { // Nếu đã chết hoặc đang trong trạng thái chết, không nhận thêm sát thương
        return false;
    }

    // Armour always leaves at least a scratch, so a badly matched tower is
    // weak rather than completely useless.
    const int effectiveDamage = ignoreArmour ? damage : std::max(1, damage - _armour);
    _health -= effectiveDamage;

    // Cập nhật thanh máu
    float healthPercent = (_maxHealth > 0) ? (static_cast<float>(_health) / _maxHealth) : 0.0f;
    _healthBarFill.setSize({ _healthBarBackground.getSize().x * healthPercent, _healthBarBackground.getSize().y });
    if (healthPercent > 0.6f) _healthBarFill.setFillColor(sf::Color::Green);
    else if (healthPercent > 0.3f) _healthBarFill.setFillColor(sf::Color::Yellow);
    else _healthBarFill.setFillColor(sf::Color::Red);

    // Kiểm tra xem enemy có chết sau khi nhận sát thương không
    if (_health <= 0) {
        _health = 0; // Đảm bảo máu không bị âm
        _currentState = EnemyState::DYING; // Chuyển sang trạng thái "chết"
        setAnimation(_currentState, _currentDirection); // Bắt đầu animation chết
        return true; // **QUAN TRỌNG**: Báo cho cgame biết rằng enemy đã bị tiêu diệt
    }

    return false; // Nếu chưa chết, trả về false
}

void cenemy::setAnimation(EnemyState state, MovementDirection direction) {
    if (_animations.count(state) && _animations[state].count(direction)) {
        Animation& anim = _animations[state][direction];
        if (!anim.texturePath.empty()) {
            _sprite.setTexture(_gameInstance->getTexture(anim.texturePath), true);
        }
        _currentFrameRect = sf::IntRect(0, 0, anim.frameSize.x, anim.frameSize.y);
        _sprite.setTextureRect(_currentFrameRect);
        if (anim.frameCount > 0 && anim.duration > 0) {
            _timePerFrame = sf::seconds(anim.duration / static_cast<float>(anim.frameCount));
        }
        else {
            _timePerFrame = sf::seconds(1.f);
        }
        _sprite.setOrigin(anim.frameSize.x / 2.f, anim.frameSize.y / 2.f);
        _currentFrame = 0;
        _elapsedTime = sf::Time::Zero;
    }
}

void cenemy::update(sf::Time deltaTime) {
    if (_currentState == EnemyState::DEAD) return;

    const float dt = deltaTime.asSeconds();
    const bool was = _reverse > 0;
    for (float* t : { &_reverse, &_immune, &_slowT, &_flash }) {
        *t = std::max(0.f, *t - dt);
    }
    if (was && _reverse <= 0 && _currentState == WALKING) {
        setTravelled(_travelled);
    }
    // Logic animation
    auto it_state = _animations.find(_currentState);
    if (it_state == _animations.end()) return;
    auto it_dir = it_state->second.find(_currentDirection);
    if (it_dir == it_state->second.end()) return;
    const Animation& currentAnim = it_dir->second;

    if (_timePerFrame > sf::Time::Zero) {
        _elapsedTime += deltaTime;
        if (_elapsedTime >= _timePerFrame) {
            _elapsedTime -= _timePerFrame;
            int frameCount = currentAnim.frameCount;

            if (_currentState == EnemyState::DYING) {
                _currentFrame++;
                if (_currentFrame >= frameCount) {
                    _currentFrame = frameCount - 1;
                    _currentState = EnemyState::DEAD;
                    _isActive = false;
                }
            }
            else {
                _currentFrame = (_currentFrame + 1) % frameCount;
            }
            _currentFrameRect.left = _currentFrame * currentAnim.stride;
            _sprite.setTextureRect(_currentFrameRect);
        }
    }

    // Logic di chuyển
    if (_currentState == EnemyState::WALKING) {
        updateMovement(deltaTime);
    }

    // Cập nhật vị trí cuối cùng để render
    sf::Vector2f finalRenderPosition = _currentPosition.toVector2f();
    if (!currentAnim.yOffsets.empty() && _currentFrame < currentAnim.yOffsets.size()) {
        finalRenderPosition.y += currentAnim.yOffsets[_currentFrame];
    }
    if (_flying) {
        finalRenderPosition.y -= 24;
    }
    _sprite.setPosition(finalRenderPosition);
}

void cenemy::render(sf::RenderTarget& window) {
    if (isReadyForRemoval()) return;
    static sf::Texture sh;
    static bool ok = [] {
        sf::Image im;
        im.create(24, 10, sf::Color::Transparent);
        for (int y = 0; y < 10; ++y) {
            for (int x = 0; x < 24; ++x) {
                const float d = std::hypot((x - 11.5f) / 12, (y - 4.5f) / 5);
                if (d < .8f || (d < 1 && (x + y) % 2)) {
                    im.setPixel(x, y, sf::Color(12, 15, 42, 90));
                }
            }
        }
        return sh.loadFromImage(im);
    }();
    (void)ok;
    sf::Sprite q(sh);
    q.setOrigin(12, 5);
    const float k = _big ? 4.4f : _mid ? 3.4f : 2.f;
    q.setScale(k, k);
    q.setPosition(_currentPosition.x, _currentPosition.y + (_big ? 66.f : _mid ? 36.f : 28.f));
    window.draw(q);
    const bool cracked = _kind == EnemyType::CRUST && armourNow >= 0;
    _sprite.setColor(_slowT > 0     ? sf::Color(140, 200, 255)
                     : _reverse > 0 ? sf::Color(255, 226, 150)
                     : cracked      ? sf::Color(255, 170, 110)
                                    : sf::Color::White);
    const sf::Vector2f was = _sprite.getScale();
    if (_kind == EnemyType::TURTLE && armourNow >= 0) { // lat ngua (mat giap) hay rut mai
        _sprite.setScale(was.x, armourNow ? was.y * .82f : -was.y);
    }
    else if (_kind == EnemyType::SPAWNER && drag == 0 && isAlive()) { // phong co
        const float k = 1.08f + .06f * std::sin(skill * 30);
        _sprite.setScale(was.x * k, was.y * k);
    }
    window.draw(_sprite);
    if (_flash > 0) {
        _sprite.setColor(sf::Color(255, 255, 255, 130));
        window.draw(_sprite, sf::BlendAdd);
    }
    _sprite.setScale(was);
}

float cenemy::barY() const {
    const float half = _currentFrameRect.height * std::abs(_sprite.getScale().y) / 2.f;
    return _currentPosition.y - (_big || _mid ? half * .8f : 40.f) - (_flying ? 24.f : 0.f) - HEALTH_BAR_Y_OFFSET;
}

void cenemy::renderHealthBar(sf::RenderTarget& window) {
    if (isReadyForRemoval() || !canHit()) return;

    // Undamaged enemies show no bar at all. A wave of full-health monsters
    // used to drag a wall of green bars across the map, which is exactly the
    // clutter that made bars overlap neighbouring enemies.
    if (_maxHealth <= 0 || _health >= static_cast<float>(_maxHealth)) return;

    const float healthBarX = _currentPosition.x, healthBarY = barY();

    _healthBarBackground.setPosition(healthBarX, healthBarY);
    _healthBarFill.setPosition(healthBarX - _healthBarBackground.getSize().x / 2.f, healthBarY);

    window.draw(_healthBarBackground);
    window.draw(_healthBarFill);
}

// Enemies are painted back-to-front by their feet, so the one lower on the
// screen correctly overlaps the one behind it.
float cenemy::getRenderDepth() const {
    return _currentPosition.y;
}

void cenemy::setTravelled(float d) {
    if (_cum.empty()) {
        return;
    }
    _travelled = std::max(0.f, d);
    size_t i = 1;
    while (i < _cum.size() && _cum[i] <= _travelled) {
        ++i;
    }
    _currentPathIndex = i;
    if (i >= _cum.size()) {
        _currentPosition = _path.back();
        return;
    }
    const sf::Vector2f a = _path[i - 1].toVector2f(), b = _path[i].toVector2f();
    const float seg = std::max(.001f, _cum[i] - _cum[i - 1]);
    const float s = _travelled - _cum[i - 1];
    sf::Vector2f p = a + (b - a) * (s / seg);
    if (_lane != 0) {
        auto side = [&](size_t k) { // phap tuyen cua doan duong k
            const sf::Vector2f d = _path[k].toVector2f() - _path[k - 1].toVector2f();
            return sf::Vector2f(-d.y, d.x) / std::max(.001f, _cum[k] - _cum[k - 1]);
        };
        // Quanh goc re thi noi dan sang phap tuyen cua doan ke, khong nhay cho.
        const float r = std::abs(_lane) * 1.5f, in = .5f - s / (2 * r), out = .5f - (seg - s) / (2 * r);
        sf::Vector2f n = side(i);
        if (in > 0 && i > 1) {
            n += (side(i - 1) - n) * in;
        }
        else if (out > 0 && i + 1 < _cum.size()) {
            n += (side(i + 1) - n) * out;
        }
        p += n * _lane;
    }
    _currentPosition = cpoint(p);
    _targetPosition = _path[i];
    sf::Vector2f h = (b - a) / seg;
    if (_reverse > 0) {
        h = -h;
    }
    if (h == _heading) {
        return;
    }
    _heading = h;
    const MovementDirection nd = std::abs(h.y) > std::abs(h.x) ? (h.y < 0 ? UP : DOWN) : SIDE;
    if (nd != _currentDirection) {
        const int keep = _currentFrame;
        _currentDirection = nd;
        setAnimation(_currentState, nd);
        _currentFrame = keep;
        _currentFrameRect.left = keep * _animations[_currentState][nd].stride;
        _sprite.setTextureRect(_currentFrameRect);
    }
    applyDirectionalFlip(h);
}
void cenemy::updateMovement(sf::Time deltaTime) {
    if (hasReachedEnd()) {
        _isActive = false;
        return;
    }
    setTravelled(_travelled + velocity() * deltaTime.asSeconds());
}

float cenemy::velocity() const {
    // The x2 is baked into the tuned speed values in setupEnemyTypes.
    float v = _speed * 2.f;
    if (_slowT > 0) {
        v *= 1 - _slowK;
    }
    if (_reverse > 0) {
        v *= _flying ? -2.f : -1.f;
    }
    return v * drag;
}

sf::Vector2f cenemy::at(float d) const {
    size_t i = 1;
    while (i + 1 < _cum.size() && _cum[i] <= d) {
        ++i;
    }
    if (i >= _cum.size()) {
        return getPosition();
    }
    const sf::Vector2f a = _path[i - 1].toVector2f(), b = _path[i].toVector2f();
    return a + (b - a) * std::max(0.f, std::min(1.f, (d - _cum[i - 1]) / std::max(.001f, _cum[i] - _cum[i - 1])));
}

sf::Vector2f cenemy::ahead(float s) const {
    const float v = velocity(), back = std::min(s, _reverse); // het chuong thi lai di toi
    return at(std::max(0.f, _travelled + v * back + (_reverse > 0 ? std::abs(v) : v) * (s - back)));
}

void cenemy::renderGhost(sf::RenderTarget& t) {
    sf::Sprite s(_sprite);
    s.setColor(sf::Color(190, 214, 255, 95));
    t.draw(s);
}

bool cenemy::ring(float s) {
    if (_bellProof || _immune > 0) {
        return false;
    }
    _reverse = _reverseMax = _bossy ? s * .5f : s;
    _immune = _reverse + 8;
    setTravelled(_travelled);
    return true;
}

cenemy::Zone cenemy::zoneFrom(const sf::Vector2f& src) const {
    const sf::Vector2f d = src - getPosition();
    const float l = std::hypot(d.x, d.y);
    if (l < 1) {
        return SIDE_ZONE;
    }
    const float k = (d.x * _heading.x + d.y * _heading.y) / l;
    return k > .45f ? FRONT : k < -.45f ? BACK : SIDE_ZONE;
}

void cenemy::restore(const State& s) {
    _maxHealth = std::max(1, int(s.maxHp));
    _moneyValue = s.money;
    _slowT = s.slowT;
    _slowK = s.slowK;
    skill = s.skill;
    _reverse = _reverseMax = s.reverse;
    _immune = s.immune;
    _heading = {};
    setTravelled(s.travelled);
    setHealth(std::min((float)_maxHealth, _health));
}

void cenemy::heal(float hp) {
    if (isAlive()) {
        setHealth(std::min((float)_maxHealth, _health + hp));
    }
}

int cenemy::getMoneyValue() const { return _moneyValue; }

void cenemy::applyDirectionalFlip(const sf::Vector2f& directionVec) {
    float scaleY = _sprite.getScale().y;
    float scaleX = std::abs(_sprite.getScale().x);
    if (_currentDirection == MovementDirection::SIDE) {
        if (directionVec.x < 0) {
            _sprite.setScale(scaleX, scaleY);
        }
        else {
            _sprite.setScale(-scaleX, scaleY);
        }
    }
    else {
        _sprite.setScale(scaleX, scaleY);
    }
}

bool cenemy::isAlive() const { return _health > 0 && _currentState == EnemyState::WALKING; }
bool cenemy::hasReachedEnd() const { return _currentPathIndex >= _path.size(); }
sf::Vector2f cenemy::getPosition() const { return _currentPosition.toVector2f(); }
sf::FloatRect cenemy::getGlobalBounds() const { return _sprite.getGlobalBounds(); }
bool cenemy::isReadyForRemoval() const { return _currentState == EnemyState::DEAD || hasReachedEnd(); }
int cenemy::getTypeIndex() const { return _typeIndex; }
float cenemy::getHealth() const { return _health; }
size_t cenemy::getPathIndex() const { return _currentPathIndex; }
void cenemy::setHealth(float newHealth) {
    _health = newHealth;
    if (_maxHealth > 0) {
        float healthPercent = (_health < 0) ? 0 : (_health / _maxHealth);
        _healthBarFill.setSize({ _healthBarBackground.getSize().x * healthPercent, _healthBarBackground.getSize().y });
        if (healthPercent > 0.6f) _healthBarFill.setFillColor(sf::Color::Green);
        else if (healthPercent > 0.3f) _healthBarFill.setFillColor(sf::Color::Yellow);
        else _healthBarFill.setFillColor(sf::Color::Red);
    }
}
void cenemy::setPosition(const cpoint& pos) { _currentPosition = pos; }
void cenemy::setPathIndex(int newPathIndex) {
    if (newPathIndex >= 0 && static_cast<size_t>(newPathIndex) <= _path.size()) {
        const size_t i = std::max(1, newPathIndex);
        const cpoint a = _path[i - 1];
        setTravelled(_cum[i - 1] + std::hypot(_currentPosition.x - a.x, _currentPosition.y - a.y));
    }
}

int cenemy::getId() const {
    return _id;
}

int cenemy::getArmour() const { return _armour; }
int cenemy::getLivesCost() const { return _livesCost; }
const std::string& cenemy::getName() const { return _name; }