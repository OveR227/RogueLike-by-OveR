#pragma once

#include "game_types.hpp"
#include "visual_fx.hpp"
#include <string>

// Подбираем размер текста под доступную ширину.
inline void fitText(sf::Text& text, float maxWidth) {
    while (text.getCharacterSize() > 12 && text.getLocalBounds().size.x > maxWidth)
        text.setCharacterSize(text.getCharacterSize() - 1);
}

// Сохраняем пропорции игрового поля при изменении окна.
inline void updateView(sf::RenderWindow& window, sf::View& view) {
    const sf::Vector2u size = window.getSize();
    if (size.x == 0 || size.y == 0) return;
    float windowRatio = static_cast<float>(size.x) / size.y;
    float gameRatio = SCREEN_W / SCREEN_H;
    if (windowRatio > gameRatio) {
        float width = gameRatio / windowRatio;
        view.setViewport(sf::FloatRect({ (1.f - width) / 2.f, 0.f },
                                        { width, 1.f }));
    } else {
        float height = windowRatio / gameRatio;
        view.setViewport(sf::FloatRect({ 0.f, (1.f - height) / 2.f },
                                        { 1.f, height }));
    }
    window.setView(view);
}

// Рисуем рамку и заполнение шкалы здоровья.
inline void drawHealthBar(sf::RenderWindow& window, sf::Sprite& frame,
                   sf::Sprite& fill, sf::Vector2f position,
                   sf::Vector2f fillOffset, int fullWidth, int height,
                   int frameHeight, int hp, int maximum) {
    sf::RectangleShape empty({ static_cast<float>(fullWidth),
                               static_cast<float>(height) });
    empty.setPosition(position + fillOffset);
    empty.setFillColor(sf::Color(28, 13, 18));
    window.draw(empty);
    const int width = std::clamp(hp * fullWidth / maximum, 0, fullWidth);
    if (width > 0) {
        fill.setTextureRect(sf::IntRect(
            { 0, frameHeight }, { width, height }));
        fill.setPosition(position + fillOffset);
        window.draw(fill);
    }
    frame.setPosition(position);
    window.draw(frame);
}

// Рисуем врагов, анимации и индикаторы здоровья.
inline void drawEnemies(sf::RenderWindow& window, const std::vector<Enemy>& enemies,
                 sf::Sprite& bar, sf::Sprite& fill, sf::Text& label,
                 const sf::Texture& effects) {
    for (const Enemy& enemy : enemies) {
        if (!enemy.active || !enemy.alive) continue;
        window.draw(enemy.sprite);
        if (enemy.finalBoss) continue;
        if (enemy.kind == EnemyKind::Wisp && enemy.windup > 0.f)
            drawCombatFX(window, effects, 0,
                static_cast<int>((0.55f - enemy.windup) / 0.12f) % 4,
                enemy.sprite.getPosition() + sf::Vector2f{32.f, 24.f}, 42.f);
        const sf::Vector2f position = enemy.sprite.getPosition() +
            sf::Vector2f{ -28.f, -38.f };
        drawHealthBar(window, bar, fill, position, { 18.f, 11.f },
                      84, 10, 30, enemy.hp, enemy.maxHP);
        label.setString((enemy.boss ? std::wstring(L"\u0421\u0422\u0420\u0410\u0416 ") : std::wstring()) + std::to_wstring(enemy.hp) + L"/" +
                        std::to_wstring(enemy.maxHP));
        label.setOrigin(label.getLocalBounds().getCenter());
        label.setPosition({ position.x + 60.f, position.y + 16.f });
        window.draw(label);
        if (enemy.windup > 0.f) {
            sf::RectangleShape warningBackground({ 40.f, 6.f });
            warningBackground.setPosition(enemy.sprite.getPosition() +
                                          sf::Vector2f{ 12.f, -49.f });
            warningBackground.setFillColor(sf::Color(48, 23, 20));
            window.draw(warningBackground);
            const float duration = enemy.kind == EnemyKind::Wisp ? 0.55f :
                enemy.kind == EnemyKind::Drowned ? (enemy.boss && enemy.hp <= 60 ? 0.55f : 0.7f) :
                enemy.spider ? 0.28f : 0.35f;
            sf::RectangleShape warning({
                40.f * std::clamp(enemy.windup / duration, 0.f, 1.f), 6.f });
            warning.setPosition(warningBackground.getPosition());
            warning.setFillColor(sf::Color(255, 165, 70));
            window.draw(warning);
        }
    }
}

// Рисуем летящие снаряды и их эффекты.
inline void drawProjectiles(sf::RenderWindow& window,
                     const std::vector<EnemyProjectile>& projectiles,
                     const sf::Texture& effects) {
    for (const EnemyProjectile& shot : projectiles) {
        const float angle = std::atan2(shot.velocity.y, shot.velocity.x) * 180.f / 3.14159265f;
        drawCombatFX(window, effects, shot.shadow ? 1 : 0,
            static_cast<int>(shot.age / 0.09f) % 4, shot.position,
            shot.shadow ? 62.f : 45.f, angle);
    }
}
