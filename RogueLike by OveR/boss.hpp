#pragma once
#include "enemies.hpp"
#include "visual_fx.hpp"

// Бой с боссом: перед атакой показываем предупреждение, после неё даём окно для удара.
struct BossEncounter {
    enum class Attack { None, Slam, Bolts, Seals };
    Attack attack = Attack::None;
    float intro = 2.5f;
    float cooldown = 1.f;
    float warning = 0.f;
    float warningDuration = 1.f;
    float flash = 0.f;
    float visualTime = 0.f;
    float deathTime = 0.f;
    float playerGrace = 0.f;
    bool announced = false;
    bool rewarded = false;
    int pattern = 0;
    sf::Vector2f origin{};
    sf::Vector2f aim{};
    std::vector<sf::Vector2f> seals;

    // Наносим урон с учётом краткой защиты после попадания.
    void hitPlayer(int damage, int& hp, Animation& animation,
                   std::vector<CombatEvent>& events) {
        if (hp <= 0 || playerGrace > 0.f) return;
        hp = std::max(0, hp - damage);
        animation.start(Animation::Action::Hurt);
        events.push_back(CombatEvent::PlayerHit);
        playerGrace = 0.65f;
    }

    // Переключаем фазы, предупреждения, атаки и анимацию смерти босса.
    void update(Enemy& boss, sf::Sprite& player, Animation& hero,
                int& hp, const Level& level, float dt,
                std::vector<CombatEvent>& events,
                std::vector<EnemyProjectile>& projectiles) {
        visualTime += dt;
        playerGrace = std::max(0.f, playerGrace - dt);
        flash = std::max(0.f, flash - dt);
        if (!boss.alive || hp <= 0) {
            attack = Attack::None;
            seals.clear();
            projectiles.clear();
            if (!boss.alive) {
                deathTime += dt;
                boss.animation.action = Animation::Action::Hurt;
                boss.animation.actionTime = std::min(ACTION_LENGTH - 0.001f,
                    deathTime / 0.72f * ACTION_LENGTH);
                applyEnemyAnimation(boss);
                boss.sprite.setColor(sf::Color::White);
            }
            return;
        }
        boss.hitFlash = std::max(0.f, boss.hitFlash - dt);
        const bool enraged = boss.hp <= boss.maxHP / 2;
        bool moving = false;
        if (intro > 0.f) {
            intro = std::max(0.f, intro - dt);
        } else if (warning > 0.f) {
            warning = std::max(0.f, warning - dt);
            if (warning == 0.f) {
                boss.animation.start(Animation::Action::Attack);
                flash = 0.48f;
                if (attack == Attack::Slam) {
                    if (lengthOf(spriteCenter(player) - origin) < 126.f &&
                        level.canSee(origin, spriteCenter(player)))
                        hitPlayer(18, hp, hero, events);
                } else if (attack == Attack::Seals) {
                    for (auto seal : seals)
                        if (lengthOf(spriteCenter(player) - seal) < 62.f)
                            hitPlayer(16, hp, hero, events);
                } else if (attack == Attack::Bolts) {
                    const auto delta = aim - origin;
                    const float angle = std::atan2(delta.y, delta.x);
                    const int half = enraged ? 2 : 1;
                    for (int i = -half; i <= half; ++i) {
                        const float a = angle + i * 0.26f;
                        projectiles.push_back({origin,
                            {std::cos(a) * 185.f, std::sin(a) * 185.f}, 4.f, 10, true});
                    }
                }
                // После каждой атаки, в том числе во второй фазе, босс уязвим для ответного удара.
                cooldown = enraged ? 1.f : 1.35f;
            }
        } else {
            cooldown = std::max(0.f, cooldown - dt);
            if (flash <= 0.f) {
                attack = Attack::None;
                seals.clear();
            }
            // Во время восстановления босс стоит на месте: герой может атаковать.
            if (cooldown <= 0.f) {
                if (pattern % 3 == 0 &&
                    lengthOf(spriteCenter(boss.sprite) - spriteCenter(player)) > 95.f) {
                    moving = moveToward(boss.sprite, player.getPosition(),
                                        enraged ? 100.f : 78.f, dt, level);
                } else {
                    attack = pattern % 3 == 0 ? Attack::Slam :
                             pattern % 3 == 1 ? Attack::Bolts : Attack::Seals;
                    ++pattern;
                    origin = spriteCenter(boss.sprite);
                    aim = spriteCenter(player);
                    warningDuration = attack == Attack::Seals ? 1.25f :
                                      enraged ? 0.85f : 1.1f;
                    warning = warningDuration;
                    seals.clear();
                    if (attack == Attack::Seals) {
                        seals.push_back(aim);
                        if (enraged) {
                            seals.push_back(aim + sf::Vector2f{130.f, 0.f});
                            seals.push_back(aim - sf::Vector2f{130.f, 0.f});
                        }
                    }
                }
            }
        }
        boss.animation.direction = directionToward(boss.sprite.getPosition(), player.getPosition());
        boss.animation.update(dt, moving);
        if (warning > 0.f) {
            boss.animation.action = Animation::Action::Attack;
            boss.animation.actionTime = (1.f - warning / warningDuration) * ACTION_FRAME * 1.9f;
        } else if (flash > 0.f) {
            boss.animation.action = Animation::Action::Attack;
            boss.animation.actionTime = std::min(ACTION_LENGTH - 0.001f,
                2.f * ACTION_FRAME + (1.f - flash / 0.48f) * 2.f * ACTION_FRAME);
        } else if (!moving && boss.animation.action == Animation::Action::None) {
            boss.animation.walkFrame = static_cast<int>(visualTime / 0.18f) % 4;
        }
        applyEnemyAnimation(boss);
        boss.sprite.setColor(boss.hitFlash > 0.f ? sf::Color(255, 175, 150) :
            enraged ? sf::Color(255, 205, 185) : sf::Color::White);
    }

    // Рисуем предупреждения и эффекты атак босса.
    void draw(sf::RenderWindow& window, const sf::Texture& effects) const {
        if (warning <= 0.f && flash <= 0.f) return;
        const bool struck = warning <= 0.f;
        const auto ring = [&](sf::Vector2f at, float radius) {
            sf::CircleShape shape(radius, 64);
            shape.setOrigin({radius, radius});
            shape.setPosition(at);
            shape.setFillColor(struck ? sf::Color(190, 75, 100, 105) :
                                       sf::Color(155, 77, 60, 45));
            shape.setOutlineThickness(3.f);
            shape.setOutlineColor(sf::Color(225, 155, 108, 220));
            window.draw(shape);
            if (!struck) {
                const float r = radius * (1.f - warning / warningDuration);
                sf::CircleShape progress(r, 48);
                progress.setOrigin({r, r});
                progress.setPosition(at);
                progress.setFillColor(sf::Color(190, 105, 80, 35));
                window.draw(progress);
            }
        };
        const int frame = std::min(3, static_cast<int>((0.48f - flash) / 0.12f));
        if (struck && attack == Attack::Slam)
            drawCombatFX(window, effects, 3, frame, origin, 300.f);
        if (struck && attack == Attack::Seals)
            for (auto p : seals) drawCombatFX(window, effects, 2, frame, p, 150.f);
        if (attack == Attack::Slam) ring(origin, 126.f);
        if (attack == Attack::Seals)
            for (auto p : seals) ring(p, 62.f);
        if (attack == Attack::Bolts) {
            ring(origin, 36.f);
            ring(aim, 22.f);
        }
    }
};
