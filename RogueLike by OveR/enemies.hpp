#pragma once

#include "level.hpp"

// Центр спрайта для расчёта расстояний и направлений.
inline sf::Vector2f spriteCenter(const sf::Sprite& sprite) {
    return sprite.getPosition() + sf::Vector2f{ 32.f, 32.f };
}

// Размер кадра зависит от вида врага.
inline int enemyFrameSize(const Enemy& enemy) {
    return enemy.kind == EnemyKind::Drowned ||
           enemy.kind == EnemyKind::Wisp ? 256 : CELL;
}

// В атласе стража строки разной высоты: сохраняем позы целиком.
// Положение ступней не зависит от логической клетки столкновений.
inline void applyEnemyAnimation(Enemy& enemy) {
    if (enemy.boss) {
        // Отступы измерены по прозрачности: строки с позами имеют разную высоту.
        constexpr int guardRows[7]{0, 244, 500, 741, 985, 1260, 1536};
        constexpr int shadowRows[7]{0, 250, 487, 737, 985, 1246, 1536};
        constexpr int guardFeet[6]{226, 486, 724, 976, 1238, 1497};
        constexpr int shadowFeet[6]{235, 478, 723, 974, 1227, 1504};
        constexpr int guardCols[6][5]{
            {0,256,512,764,1024}, {0,261,513,769,1024}, {0,252,520,770,1024},
            {0,261,523,776,1024}, {0,261,516,770,1024}, {0,245,522,778,1024}};
        constexpr int shadowCols[6][5]{
            {0,261,515,763,1024}, {0,259,501,762,1024}, {0,248,507,762,1024},
            {0,263,509,765,1024}, {0,250,507,763,1024}, {0,268,514,763,1024}};
        const auto& anim = enemy.animation;
        int row = anim.action == Animation::Action::None ? anim.direction :
            anim.action == Animation::Action::Attack ? 4 : 5;
        if (enemy.finalBoss && row == 2) row = 3;
        else if (enemy.finalBoss && row == 3) row = 2;
        const int frame = anim.action == Animation::Action::None ? anim.walkFrame :
            std::min(static_cast<int>(anim.actionTime / ACTION_FRAME), 3);
        const auto& rows = enemy.finalBoss ? shadowRows : guardRows;
        const auto& feet = enemy.finalBoss ? shadowFeet : guardFeet;
        const auto& cols = enemy.finalBoss ? shadowCols : guardCols;
        const int x0 = cols[row][frame];
        enemy.sprite.setTextureRect(sf::IntRect({x0, rows[row]},
            {cols[row][frame + 1] - x0, rows[row + 1] - rows[row]}));
        const float scale = (enemy.finalBoss ? 142.f : 92.f) / 256.f;
        enemy.sprite.setScale({scale, scale});
        enemy.sprite.setOrigin({frame * 256.f + 128.f - x0 - 32.f / scale,
            static_cast<float>(feet[row] - rows[row]) - 58.f / scale});
        return;
    }
    if (enemy.kind != EnemyKind::Drowned) {
        enemy.animation.apply(enemy.sprite, enemyFrameSize(enemy));
        return;
    }
    const auto& anim = enemy.animation;
    const int row = anim.action == Animation::Action::None ? anim.direction :
        anim.action == Animation::Action::Attack ? 4 : 5;
    const int frame = anim.action == Animation::Action::None ? anim.walkFrame :
        std::min(static_cast<int>(anim.actionTime / ACTION_FRAME), 3);
    constexpr std::array<int, 7> edges{0, 256, 505, 735, 944, 1240, 1536};
    // Опорная линия каждой позы не даёт спрайту подпрыгивать при ходьбе.
    constexpr int feet[6][4] = {
        {242, 242, 242, 242}, {485, 485, 485, 485},
        {700, 700, 700, 700}, {928, 928, 928, 928},
        {1195, 1195, 1215, 1195}, {1480, 1480, 1480, 1480}
    };
    enemy.sprite.setTextureRect(sf::IntRect(
        {frame * 256, edges[row]}, {256, edges[row + 1] - edges[row]}));
    const float scale = enemy.finalBoss ? 0.52f : 0.34f;
    enemy.sprite.setScale({scale, scale});
    enemy.sprite.setOrigin({128.f - 32.f / scale,
        static_cast<float>(feet[row][frame] - edges[row]) - 58.f / scale});
}

// Проверяем дистанцию ближней атаки.
inline bool inAttackRange(const sf::Sprite& a, const sf::Sprite& b) {
    return lengthOf(spriteCenter(a) - spriteCenter(b)) < 58.f;
}

// Двигаем персонажа с проверкой столкновений.
inline bool moveActor(sf::Sprite& actor, sf::Vector2f delta, const Level& level) {
    bool moved = false;
    sf::Vector2f pos = actor.getPosition();
    pos.x += delta.x;
    if (level.canStand(pos)) {
        actor.setPosition(pos);
        moved = moved || delta.x != 0.f;
    }
    pos = actor.getPosition();
    pos.y += delta.y;
    if (level.canStand(pos)) {
        actor.setPosition(pos);
        moved = moved || delta.y != 0.f;
    }
    return moved;
}

// Движение к заданной точке.
inline bool moveToward(sf::Sprite& enemy, sf::Vector2f destination,
                float speed, float dt, const Level& level) {
    if (lengthOf(enemy.getPosition() - destination) < 3.f) return false;
    sf::Vector2f target = level.nextStep(enemy.getPosition(), destination);
    sf::Vector2f direction = target - enemy.getPosition();
    float distance = lengthOf(direction);
    if (distance < 0.5f) return false;
    float step = std::min(speed * dt, distance);
    return moveActor(enemy, { direction.x / distance * step,
                              direction.y / distance * step }, level);
}

// Прокладываем погоню с учётом препятствий.
inline bool chase(sf::Sprite& enemy, const sf::Sprite& player,
           float speed, float dt, const Level& level) {
    return !inAttackRange(enemy, player) &&
        moveToward(enemy, player.getPosition(), speed, dt, level);
}

// Обновляем обнаружение героя и потерю цели.
inline void updateAwareness(EnemyAwareness& mind, const sf::Sprite& enemy,
                     const sf::Sprite& player, const Level& level,
                     float dt, float detectionRadius, float loseRadius) {
    const sf::Vector2f eyes = enemy.getPosition() + sf::Vector2f{ 32.f, 52.f };
    const sf::Vector2f target = player.getPosition() + sf::Vector2f{ 32.f, 52.f };
    const float distance = lengthOf(target - eyes);
    const bool visible = distance <= loseRadius && level.canSee(eyes, target);
    if (!mind.alerted) {
        mind.noticeTime = distance <= detectionRadius && visible ?
            mind.noticeTime + dt : std::max(0.f, mind.noticeTime - 2.f * dt);
        if (mind.noticeTime >= 0.55f) {
            mind.alerted = true;
            mind.lostTime = 0.f;
        }
    } else {
        mind.lostTime = visible ? 0.f : mind.lostTime + dt;
        if (mind.lostTime >= 2.5f) {
            mind.alerted = false;
            mind.noticeTime = 0.f;
        }
    }
}

// Состояние врагов и бой находятся здесь; main.cpp управляет только ходом игры.
inline void resetEnemies(std::vector<Enemy>& enemies, bool floodedStage = false) {
    for (std::size_t i = 0; i < enemies.size(); ++i) {
        Enemy& enemy = enemies[i];
        enemy.sprite.setPosition(enemy.spawn);
        enemy.mind = EnemyAwareness{};
        enemy.mind.home = enemy.spawn;
        enemy.animation = Animation{};
        applyEnemyAnimation(enemy);
        if (enemy.kind != EnemyKind::Drowned) enemy.sprite.setScale(enemyFrameSize(enemy) == CELL ?
            sf::Vector2f{ 1.f, 1.f } : sf::Vector2f{ 0.25f, 0.25f });
        enemy.sprite.setColor(sf::Color::White);
        enemy.hp = enemy.maxHP;
        enemy.attackCooldown = 0.f;
        enemy.windup = 0.f;
        enemy.staggerCooldown = 0.f;
        enemy.hitFlash = 0.f;
        enemy.alive = true;
        enemy.active = floodedStage || i < 2;
    }
}

// Удар героя: сектор перед ним, базовый урон и купленный бонус.
inline void damageEnemies(const sf::Sprite& player, int facing,
                          std::vector<Enemy>& enemies,
                          std::vector<Impact>& impacts,
                          std::vector<CombatEvent>& events, int bonusDamage = 0) {
    const sf::Vector2f direction = facing == 1 ? sf::Vector2f{ 0.f, -1.f } :
        facing == 2 ? sf::Vector2f{ -1.f, 0.f } :
        facing == 3 ? sf::Vector2f{ 1.f, 0.f } : sf::Vector2f{ 0.f, 1.f };
    for (Enemy& enemy : enemies) {
        if (!enemy.active || !enemy.alive) continue;
        const sf::Vector2f offset = spriteCenter(enemy.sprite) -
                                     spriteCenter(player);
        const float distance = lengthOf(offset);
        if (distance > 70.f || distance < 0.01f ||
            (offset.x * direction.x + offset.y * direction.y) / distance < 0.25f)
            continue;
        const int damage = enemyStats(enemy.kind).damageTaken + bonusDamage;
        enemy.hp = std::max(0, enemy.hp - damage);
        enemy.hitFlash = 0.16f;
        enemy.mind.alerted = true;
        enemy.mind.lostTime = 0.f;
        // Оглушение ограничено по частоте. Повторные удары наносят урон,
        // но не позволяют бесконечно сбрасывать подготовку атаки.
        if (!enemy.finalBoss && enemy.staggerCooldown <= 0.f && enemy.hp > 0) {
            enemy.staggerCooldown = 2.2f;
            if (enemy.windup > 0.f) {
                enemy.windup = 0.f;
                enemy.attackCooldown = std::max(enemy.attackCooldown, 0.5f);
            }
            enemy.animation.start(Animation::Action::Hurt);
        }
        impacts.push_back({ spriteCenter(enemy.sprite), 0.f });
        events.push_back(CombatEvent::EnemyHit);
        if (enemy.hp == 0) {
            enemy.alive = false;
            events.push_back(CombatEvent::EnemyDied);
        }
    }
}

// Пробуждаем вторую волну первого уровня.
inline bool startSecondWave(std::vector<Enemy>& enemies, const sf::Sprite& player) {
    if (enemies.size() < 5) return false;
    if (enemies[0].alive || enemies[1].alive) return false;
    const std::array<sf::Vector2f, 3> alternateSpawns{
        cellPosition(1, 7), cellPosition(16, 8), cellPosition(2, 2)
    };
    for (std::size_t i = 2; i < enemies.size(); ++i) {
        Enemy& enemy = enemies[i];
        const sf::Vector2f alternate = alternateSpawns[i - 2];
        const sf::Vector2f center = spriteCenter(player);
        const float normalDistance = lengthOf(center -
            (enemy.spawn + sf::Vector2f{ 32.f, 32.f }));
        const float alternateDistance = lengthOf(center -
            (alternate + sf::Vector2f{ 32.f, 32.f }));
        if (normalDistance < 150.f && alternateDistance > normalDistance) {
            enemy.sprite.setPosition(alternate);
            enemy.mind.home = alternate;
        }
        enemy.active = true;
    }
    return true;
}

// Обновляем поведение врагов, атаки и попадания снарядов.
inline void updateEnemies(std::vector<Enemy>& enemies, sf::Sprite& player,
                   Animation& heroAnim, int& playerHP, const Level& level,
                   float dt, std::vector<CombatEvent>& events,
                   std::vector<EnemyProjectile>& projectiles,
                   float* projectileGrace = nullptr) {
    for (Enemy& enemy : enemies) {
        if (!enemy.active || !enemy.alive || enemy.finalBoss) continue;
        enemy.attackCooldown += dt;
        enemy.staggerCooldown = std::max(0.f, enemy.staggerCooldown - dt);
        enemy.hitFlash = std::max(0.f, enemy.hitFlash - dt);
        const bool wasWindingUp = enemy.windup > 0.f;
        bool moving = false;
        if (playerHP > 0) {
            const float detection = enemy.kind == EnemyKind::Wisp ? 330.f :
                                    enemy.spider ? 185.f : 220.f;
            const float lose = enemy.kind == EnemyKind::Wisp ? 400.f :
                               enemy.spider ? 290.f : 340.f;
            updateAwareness(enemy.mind, enemy.sprite, player,
                            level, dt, detection, lose);
            const sf::Vector2f target = enemy.mind.alerted ?
                player.getPosition() : enemy.mind.home;
            if (lengthOf(target - enemy.sprite.getPosition()) > 4.f)
                enemy.animation.direction = directionToward(
                    enemy.sprite.getPosition(), target);
            if (enemy.windup > 0.f) {
                enemy.windup -= dt;
                if (enemy.windup <= 0.f && enemy.kind == EnemyKind::Wisp &&
                    enemy.mind.alerted &&
                    level.canSee(spriteCenter(enemy.sprite),
                                 spriteCenter(player))) {
                    const sf::Vector2f start = spriteCenter(enemy.sprite);
                    const sf::Vector2f direction = spriteCenter(player) - start;
                    const float distance = lengthOf(direction);
                    if (distance > 0.01f)
                        projectiles.push_back({ start,
                            { direction.x / distance * 210.f,
                              direction.y / distance * 210.f }, 2.5f });
                } else if (enemy.windup <= 0.f &&
                    enemy.kind != EnemyKind::Wisp &&
                    inAttackRange(enemy.sprite, player) &&
                    level.canSee(spriteCenter(enemy.sprite),
                                 spriteCenter(player))) {
                    playerHP = std::max(0, playerHP - (enemy.boss ? 18 : enemyStats(enemy.kind).damage));
                    heroAnim.start(Animation::Action::Hurt);
                    events.push_back(CombatEvent::PlayerHit);
                }
            } else if (enemy.animation.action == Animation::Action::None)
                moving = enemy.kind == EnemyKind::Wisp && enemy.mind.alerted ?
                    (lengthOf(enemy.sprite.getPosition() - player.getPosition()) >
                     235.f && moveToward(enemy.sprite, player.getPosition(),
                                        85.f, dt, level)) : enemy.mind.alerted ?
                    chase(enemy.sprite, player,
                          enemy.spider ? 115.f :
                          enemy.kind == EnemyKind::Drowned ? (enemy.boss && enemy.hp <= 60 ? 90.f : 72.f) : 100.f,
                          dt, level) :
                    moveToward(enemy.sprite, enemy.mind.home,
                               enemy.spider ? 75.f : 65.f, dt, level);
            if (enemy.windup <= 0.f && enemy.mind.alerted &&
                (enemy.kind == EnemyKind::Wisp ?
                    lengthOf(spriteCenter(enemy.sprite) - spriteCenter(player)) <
                    330.f && level.canSee(spriteCenter(enemy.sprite),
                                          spriteCenter(player)) :
                    inAttackRange(enemy.sprite, player)) &&
                enemy.attackCooldown >= (enemy.boss ? 2.f : enemyStats(enemy.kind).attackInterval) &&
                enemy.animation.action != Animation::Action::Hurt) {
                enemy.attackCooldown = 0.f;
                enemy.windup = enemy.kind == EnemyKind::Wisp ? 0.55f :
                    enemy.kind == EnemyKind::Drowned ? (enemy.boss && enemy.hp <= 60 ? 0.55f : 0.7f) :
                    enemy.spider ? 0.28f : 0.35f;
                enemy.animation.start(Animation::Action::Attack);
            }
        }
        enemy.animation.update(dt, moving);
        if (enemy.boss || enemy.kind == EnemyKind::Wisp) {
            if (enemy.windup > 0.f) {
                const float duration = enemy.kind == EnemyKind::Wisp ? 0.55f :
                    enemy.boss && enemy.hp <= 60 ? 0.55f : 0.7f;
                enemy.animation.action = Animation::Action::Attack;
                enemy.animation.actionTime = std::clamp(1.f - enemy.windup / duration, 0.f, 1.f)
                    * ACTION_FRAME * 1.9f;
            } else if (wasWindingUp) {
                enemy.animation.action = Animation::Action::Attack;
                enemy.animation.actionTime = 2.f * ACTION_FRAME;
            }
        }
        applyEnemyAnimation(enemy);
        enemy.sprite.setColor(enemy.hitFlash > 0.f ?
            sf::Color(255, 150, 150) : sf::Color::White);
    }
    for (EnemyProjectile& shot : projectiles) {
        shot.age += dt;
        const sf::Vector2f next = shot.position + shot.velocity * dt;
        shot.life -= dt;
        const int cellX = static_cast<int>(std::floor((next.x - MAP_X) / CELL));
        const int cellY = static_cast<int>(std::floor((next.y - MAP_Y) / CELL));
        if (level.blocked(cellX, cellY) ||
            !level.canSee(shot.position, next)) shot.life = 0.f;
        shot.position = next;
        if (playerHP > 0 && shot.life > 0.f &&
            lengthOf(shot.position - spriteCenter(player)) < 25.f) {
            if (projectileGrace && *projectileGrace > 0.f) {
                shot.life = 0.f;
                continue;
            }
            if (projectileGrace) *projectileGrace = 0.65f;
            playerHP = std::max(0, playerHP - shot.damage);
            heroAnim.start(Animation::Action::Hurt);
            events.push_back(CombatEvent::PlayerHit);
            shot.life = 0.f;
        }
    }
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
        [](const EnemyProjectile& shot) { return shot.life <= 0.f; }),
        projectiles.end());
}


// Создаём состав врагов главы; позиции, характеристики и боссы собраны в одном месте.
inline void populateStageEnemies(std::vector<Enemy>& enemies, int stage,
    sf::Texture& goblinTexture, sf::Texture& spiderTexture,
    sf::Texture& drownedTexture, sf::Texture& wispTexture,
    sf::Texture& guardianTexture, sf::Texture& shadowTexture) {
    if (stage == 1) {
        enemies.emplace_back(goblinTexture, cellPosition(9, 7), EnemyKind::Goblin);
        enemies.emplace_back(spiderTexture, cellPosition(14, 8), EnemyKind::Spider);
        enemies.emplace_back(spiderTexture, cellPosition(5, 9), EnemyKind::Spider);
        enemies.emplace_back(spiderTexture, cellPosition(14, 2), EnemyKind::Spider);
        enemies.emplace_back(goblinTexture, cellPosition(9, 1), EnemyKind::Goblin);
    } else if (stage == 2) {
        enemies.emplace_back(drownedTexture, cellPosition(9, 8), EnemyKind::Drowned);
        enemies.emplace_back(wispTexture, cellPosition(15, 4), EnemyKind::Wisp);
        enemies.emplace_back(drownedTexture, cellPosition(4, 9), EnemyKind::Drowned);
        enemies.emplace_back(wispTexture, cellPosition(10, 2), EnemyKind::Wisp);
        enemies.emplace_back(drownedTexture, cellPosition(15, 9), EnemyKind::Drowned);
        enemies.emplace_back(guardianTexture, cellPosition(15, 3), EnemyKind::Drowned);
        enemies.back().boss = true;
        enemies.back().maxHP = 120;
        enemies.emplace_back(wispTexture, cellPosition(9, 9), EnemyKind::Wisp);
    } else {
        enemies.emplace_back(shadowTexture, cellPosition(9, 3), EnemyKind::Drowned);
        enemies.back().boss = true;
        enemies.back().finalBoss = true;
        enemies.back().maxHP = 300;
    }
}
