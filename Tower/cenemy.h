#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <map>
#include <string>
#include "cpoint.h"
#include <algorithm>

// Forward-declare cgame và EnemyType để tránh include vòng lặp
class cgame;
struct EnemyType;

enum EnemyState { WALKING, DYING, DEAD };
enum MovementDirection { UP, DOWN, SIDE };

struct Animation {
    std::string texturePath;
    sf::Vector2i frameSize;
    int frameCount = 0;
    int stride = 0;
    float duration = 0.0f;
    std::vector<float> yOffsets;
};


class cenemy {
public:
    // SỬA ĐỔI: Thêm typeIndex vào hàm khởi tạo
    cenemy(cgame* gameInstance, const EnemyType& type, int typeIndex, const std::vector<cpoint>& path);

    void update(sf::Time deltaTime);
    // Split into two passes so the game can draw every enemy body first and
    // every health bar afterwards. Drawing each enemy's bar right after its
    // own sprite meant a bar could be painted over the enemy standing in
    // front of it, and hidden behind the one behind it.
    void render(sf::RenderTarget& window);
    void renderHealthBar(sf::RenderTarget& window);
    float getRenderDepth() const;
    bool isAlive() const;
    // Armour subtracts a flat amount from every hit, so a few heavy shots beat
    // many light ones. ignoreArmour is used by the player ability.
    bool takeDamage(int damage, bool ignoreArmour = false);

    // Huong trung don: tru dung truoc mat quai bi giap truoc chan, ban vao lung thi gap giap lung.
    enum Zone { FRONT, SIDE_ZONE, BACK };

    Zone zoneFrom(const sf::Vector2f& source) const;

    int armourAt(Zone z) const {
        return armourNow >= 0 ? armourNow : z == FRONT ? _armour : z == BACK ? _armourBack : (_armour + _armourBack) / 2;
    }

    // Hoi Chuong: di nguoc lai trong 'seconds'. false = mien chuong.
    bool ring(float seconds);

    bool isReversed() const { return _reverse > 0; }

    void slow(float factor, float seconds) {
        if (factor >= _slowK || _slowT <= 0) {
            _slowK = factor;
        }
        _slowT = std::max(_slowT, seconds);
    }

    bool isSlowed() const { return _slowT > 0; }

    void heal(float hp);

    void flash() { _flash = .09f; }

    // Trang thai chieu, luu cung ban luu.
    struct State {
        float travelled, reverse, immune, slowT, slowK, skill, maxHp;
        int money;
    };

    State state() const {
        return { _travelled, _reverse, _immune, _slowT, _slowK, skill, (float)_maxHealth, _moneyValue };
    }

    void restore(const State& s);

    float reversedFor() const { return _reverseMax - _reverse; }

    bool isFlying() const { return _flying; }

    int getKind() const { return _kind; }

    float travelled() const { return _travelled; }

    void setTravelled(float d);

    float getMaxHealth() const { return (float)_maxHealth; }

    sf::Vector2f heading() const { return _heading; }

    float pace() const { return _speed * 2.f; }

    // Giua thanh mau tren dau; chu bay dat phia tren moc nay.
    float barY() const;

    float hitRadius() const { return _big ? 38.f : _mid ? 28.f : 22.f; }

    sf::Vector2f bodyCentre() const { return _currentPosition.toVector2f() + sf::Vector2f(0, _flying ? -22.f : 2.f); }

    float skill = 0; // dong ho ky nang rieng (hoi mau, dam dat)
    // Ba gia tri duoi do cgame::zoneAndSkill dat lai moi buoc theo vung cua ban do va 'skill', nen khong can luu.
    bool hidden = false; // trong ham hoac lan duoi bun: khong nham, khong trung don
    float drag = 1;      // he so toc do; 0 = dung yen
    int armourNow = -1;  // >= 0: giap moi phia, thay cho giap goc
    int aimTower = -1;   // Phao Dai Xich: tru dang bi ngam
    float aimT = 0;

    bool canHit() const { return isAlive() && !hidden; }

    bool canRing() const { return isAlive() && !_bellProof && _immune <= 0; }

    sf::Vector2f ahead(float seconds) const; // cho dung sau chung do giay neu cu di nhu bay gio
    void renderGhost(sf::RenderTarget& t);   // bong mo qua noc ham, mat bun
    int getArmour() const;
    int getLivesCost() const;
    const std::string& getName() const;
    sf::Vector2f getPosition() const;
    sf::FloatRect getGlobalBounds() const;
    bool isActive() const { return _isActive; }
    void setActive(bool active) { _isActive = active; }
    bool hasReachedEnd() const;
    bool isReadyForRemoval() const;
    int getMoneyValue() const;
    int getId() const;

    // --- CÁC HÀM MỚI ĐỂ HỖ TRỢ LƯU/TẢI GAME ---
    int getTypeIndex() const;
    float getHealth() const;
    size_t getPathIndex() const;
    void setHealth(float newHealth);
    void setPosition(const cpoint& pos);
    void setPathIndex(int newPathIndex);

private:
    std::vector<float> _cum; // quang duong cong don toi tung diem re
    float _travelled = 0, _reverse = 0, _reverseMax = 0, _immune = 0, _slowT = 0, _slowK = 0, _flash = 0;
    int _armourBack = 0, _kind = 0;
    float _lane = 0; // lech khoi tim duong: quai nho cua ban do moi di hai hang, do chong len nhau
    bool _flying = false, _bellProof = false, _big = false, _mid = false, _bossy = false;
    float velocity() const; // px moi giay doc duong, am khi di lui
    sf::Vector2f at(float d) const;
    sf::Vector2f _heading{ 1, 0 };
    void updateMovement(sf::Time deltaTime);
    void setAnimation(EnemyState state, MovementDirection direction);
    void applyDirectionalFlip(const sf::Vector2f& directionVec);

    int _id;
    static int _nextId;
    friend struct Harness;

    cgame* _gameInstance;
    sf::Sprite _sprite;
    cpoint _currentPosition;
    cpoint _targetPosition;
    std::vector<cpoint> _path;
    size_t _currentPathIndex;
    float _speed;
    float _health; // SỬA ĐỔI: Chuyển sang float để lưu máu chính xác hơn
    int _maxHealth;
    bool _isActive;
    int _moneyValue;
    int _armour;
    int _livesCost;   // Lives lost if this enemy reaches the end.
    std::string _name;
    int _typeIndex; // THÊM MỚI: Biến để lưu chỉ số của loại quái vật
    EnemyState _currentState;
    MovementDirection _currentDirection;
    std::map<EnemyState, std::map<MovementDirection, Animation>> _animations;
    int _currentFrame;
    sf::Time _elapsedTime;
    sf::Time _timePerFrame;
    sf::IntRect _currentFrameRect;
    sf::RectangleShape _healthBarBackground;
    sf::RectangleShape _healthBarFill;
};