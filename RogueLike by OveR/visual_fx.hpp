#pragma once
#include "game_types.hpp"

// Четыре столбца — кадры; строки — висп, снаряд души, койл и реквием.
inline void drawCombatFX(sf::RenderWindow& window, const sf::Texture& texture,
                         int row, int frame, sf::Vector2f position,
                         float size, float angle = 0.f) {
    // Учитываем прозрачные отступы атласа размером 1254 × 1254.
    constexpr int rows[5]{0, 310, 584, 926, 1254};
    constexpr float anchors[4]{177.f, 450.f, 850.f, 1120.f};
    constexpr int columns[4][5]{
        {0,314,616,934,1254}, {0,310,617,926,1254},
        {0,313,614,947,1254}, {0,307,610,949,1254}};
    frame = std::clamp(frame, 0, 3);
    row = std::clamp(row, 0, 3);
    const int x0 = columns[row][frame];
    const int x1 = columns[row][frame + 1];
    const int width = x1 - x0;
    sf::Sprite effect(texture);
    effect.setTextureRect(sf::IntRect({x0, rows[row]}, {width, rows[row + 1] - rows[row]}));
    effect.setOrigin({(frame + (row < 2 ? 0.78f : 0.5f)) * 313.5f - x0, anchors[row] - rows[row]});
    effect.setPosition(position);
    effect.setScale({size / 313.5f, size / 313.5f});
    effect.setRotation(sf::degrees(angle));
    window.draw(effect);
}
