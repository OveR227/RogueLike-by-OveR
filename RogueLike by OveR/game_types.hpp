#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <utility>
#include <vector>

// SFML 3. Сетка уровня: 18 x 12 клеток по 64 пикселя.
constexpr int CELL = 64;
constexpr int MAP_W = 18;
constexpr int MAP_H = 12;
constexpr float SCREEN_W = 1200.f;
constexpr float SCREEN_H = 800.f;
constexpr float MAP_X = 24.f;
constexpr float MAP_Y = 16.f;
constexpr float ACTION_FRAME = 0.09f;
constexpr float ACTION_LENGTH = 4.f * ACTION_FRAME;
constexpr int MAX_PLAYER_HP = 100;
constexpr int PLAYER_DAMAGE_GOBLIN = 9;
constexpr int PLAYER_DAMAGE_SPIDER = 10;
constexpr float PROP_ANIMATION_LENGTH = 0.42f;
constexpr float DOOR_ANIMATION_LENGTH = 1.25f;

inline sf::Vector2f cellPosition(int x, int y) {
    return { MAP_X + x * CELL, MAP_Y + y * CELL };
}

inline float lengthOf(sf::Vector2f v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

inline int directionToward(sf::Vector2f from, sf::Vector2f to) {
    const sf::Vector2f d = to - from;
    if (std::abs(d.x) > std::abs(d.y))
        return d.x < 0.f ? 2 : 3;
    return d.y < 0.f ? 1 : 0;
}

struct Animation {
    enum class Action { None, Attack, Hurt };
    Action action = Action::None;
    int direction = 0; // 0 вниз, 1 вверх, 2 влево, 3 вправо
    int walkFrame = 0;
    float walkTime = 0.f;
    float actionTime = 0.f;

    void start(Action next) {
        action = next;
        actionTime = 0.f;
    }

    void update(float dt, bool moving) {
        if (action != Action::None) {
            actionTime += dt;
            if (actionTime >= ACTION_LENGTH) {
                action = Action::None;
                actionTime = 0.f;
                walkFrame = 0;
            }
        }
        if (action == Action::None) {
            if (moving) {
                walkTime += dt;
                while (walkTime >= 0.15f) {
                    walkTime -= 0.15f;
                    walkFrame = (walkFrame + 1) % 4;
                }
            } else {
                walkTime = 0.f;
                walkFrame = 0;
            }
        }
    }

    void apply(sf::Sprite& sprite, int frameSize = CELL) const {
        int row = direction;
        int frame = walkFrame;
        if (action != Action::None) {
            row = action == Action::Attack ? 4 : 5;
            frame = std::min(static_cast<int>(actionTime / ACTION_FRAME), 3);
        }
        sprite.setTextureRect(sf::IntRect(
            { frame * frameSize, row * frameSize },
            { frameSize, frameSize }));
    }
};

struct Impact {
    sf::Vector2f position;
    float time = 0.f;
};

enum class CombatEvent { EnemyHit, EnemyDied, PlayerHit };
enum class EnemyKind { Goblin, Spider, Drowned, Wisp };

// Единая таблица баланса: HP, урон врага, урон героя, интервал атак.
struct EnemyStats {
    int maxHP;
    int damage;
    int damageTaken;
    float attackInterval;
};

constexpr EnemyStats enemyStats(EnemyKind kind) {
    switch (kind) {
    case EnemyKind::Spider:  return { 25, 5, PLAYER_DAMAGE_SPIDER, 1.4f };
    case EnemyKind::Drowned: return { 70, 12, 9, 1.5f };
    case EnemyKind::Wisp:    return { 30, 7, 11, 2.3f };
    default:                return { 50, 16, PLAYER_DAMAGE_GOBLIN, 1.2f };
    }
}

struct EnemyProjectile {
    sf::Vector2f position;
    sf::Vector2f velocity;
    float life = 2.5f;
    int damage = 7;
    bool shadow = false;
    float age = 0.f;
};

struct EnemyAwareness {
    bool alerted = false;
    float noticeTime = 0.f;
    float lostTime = 0.f;
    sf::Vector2f home{ 0.f, 0.f };
};

struct Enemy {
    sf::Sprite sprite;
    Animation animation;
    EnemyAwareness mind;
    sf::Vector2f spawn;
    int hp;
    int maxHP;
    float attackCooldown = 0.f;
    float windup = 0.f;
    float staggerCooldown = 0.f;
    float hitFlash = 0.f;
    bool boss = false;
    bool finalBoss = false;
    bool alive = true;
    bool active = false;
    bool spider;
    EnemyKind kind;

    Enemy(sf::Texture& texture, sf::Vector2f position, EnemyKind enemyKind)
        : sprite(texture), spawn(position), hp(enemyStats(enemyKind).maxHP),
          maxHP(enemyStats(enemyKind).maxHP),
          spider(enemyKind == EnemyKind::Spider), kind(enemyKind) {}
};

struct Prop {
    int index;
    int x;
    int y;
    bool solid;
    bool breaking = false;
    bool destroyed = false;
    bool opening = false;
    bool opened = false;
    bool closing = false;
    float animationTime = 0.f;
};

struct Loot {
    enum class Kind { Coin, Potion };
    Kind kind;
    sf::Vector2f position;
};

