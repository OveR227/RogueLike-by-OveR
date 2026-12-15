#pragma once

#include "game_types.hpp"
#include <queue>

enum class DoorAction { None, Opening, Closing };

struct Level {
    bool flooded = false;
    bool arena = false;
    float waterTime = 0.f;
    std::array<std::array<bool, MAP_W>, MAP_H> walls{};
    std::array<std::array<bool, MAP_W>, MAP_H> obstacles{};
    std::vector<Prop> props;

    // Строим карту, препятствия и декорации выбранной главы.
    explicit Level(bool floodedStage = false, bool bossArena = false)
        : flooded(floodedStage), arena(bossArena) {
        for (int x = 0; x < MAP_W; ++x)
            walls[0][x] = walls[MAP_H - 1][x] = true;
        for (int y = 0; y < MAP_H; ++y)
            walls[y][0] = walls[y][MAP_W - 1] = true;

        if (arena) {
            // Открытая арена: четыре колонны служат укрытиями от снарядов.
            for (auto cell : {sf::Vector2i{4, 3}, {13, 3}, {4, 8}, {13, 8}}) {
                obstacles[cell.y][cell.x] = true;
                props.push_back({5, cell.x, cell.y, true});
            }
            for (auto cell : {sf::Vector2i{2, 2}, {15, 2}, {2, 9}, {15, 9}})
                props.push_back({3, cell.x, cell.y, false});
            return;
        }

        if (flooded) {
            for (int y = 2; y <= 9; ++y)
                if (y != 4 && y != 8) walls[y][6] = true;
            for (int y = 1; y <= 9; ++y)
                if (y != 3 && y != 7) walls[y][12] = true;
            for (int x = 6; x <= 12; ++x)
                if (x != 9) walls[6][x] = true;
            auto add = [this](int index, int x, int y, bool solid = false) {
                props.push_back({ index, x, y, solid });
                if (solid) obstacles[y][x] = true;
            };
            for (auto [x, y] : { std::pair{3, 4}, {8, 2}, {10, 9}, {14, 8} })
                add(11, x, y, true); // затопленные надгробия
            for (auto [x, y] : { std::pair{4, 8}, {9, 4}, {14, 2} })
                add(5, x, y, true); // колонны
            for (auto [x, y] : { std::pair{2, 8}, {10, 3}, {15, 7} })
                add(9, x, y); // черепа
            add(1, 15, 5, true); // саркофаг
            add(3, 3, 8);       // холодный светильник
            add(6, 8, 10);      // водоросли
            add(12, 10, 4);     // светящаяся руна
            add(14, 13, 9);     // тина
            add(15, 16, 2);     // ритуальный светильник
            add(4, 6, 4, true);
            add(4, 12, 7, true);
            // Разрушение предметов, освобождение проходов и добыча работают как на первом этаже.
            add(0, 3, 5, true);
            add(0, 10, 7, true);
            add(0, 14, 9, true);
            add(2, 5, 2, true);
            add(2, 8, 5, true);
            add(2, 15, 8, true);
            add(7, 3, 9, true);
            add(7, 11, 4, true);
            return;
        }

        // Западный зал, открытая центральная галерея и два прохода в восточный зал.
        for (int y = 1; y < 5; ++y)
            if (y != 3) walls[y][7] = true;
        for (int x = 1; x < 8; ++x)
            if (x != 4) walls[5][x] = true;
        for (int y = 5; y < 11; ++y)
            if (y != 8) walls[y][11] = true;
        for (int x = 11; x < 17; ++x)
            if (x != 14) walls[5][x] = true;
        for (int x = 2; x <= 6; ++x)
            if (x != 4) walls[8][x] = true;
        walls[2][10] = true;

        auto add = [this](int index, int x, int y, bool solid = false) {
            props.push_back({ index, x, y, solid });
            if (solid) obstacles[y][x] = true;
        };

        for (auto [x, y] : { std::pair{2, 1}, {5, 2}, {8, 4},
                             {13, 1}, {15, 9} }) add(3, x, y); // факелы
        for (auto [x, y] : { std::pair{2, 4}, {8, 8}, {15, 3} })
            add(0, x, y, true); // бочки
        for (auto [x, y] : { std::pair{5, 1}, {7, 9}, {12, 9} })
            add(2, x, y, true); // ящики
        for (auto [x, y] : { std::pair{3, 9}, {9, 3}, {14, 6} })
            add(7, x, y, true); // камни
        for (auto [x, y] : { std::pair{1, 9}, {16, 7} })
            add(8, x, y, true); // горшки
        for (auto [x, y] : { std::pair{3, 7}, {13, 7} })
            add(6, x, y); // кусты
        for (auto [x, y] : { std::pair{2, 3}, {8, 3}, {15, 6} })
            add(12, x, y); // мох
        add(15, 15, 8);    // ещё один куст
        add(4, 4, 5, true); // двери открываются клавишей E
        add(4, 14, 5, true);
        add(4, 11, 8, true);
        add(2, 15, 2, true);
        add(2, 4, 2, true);
        add(11, 10, 1, true); // надгробия
        add(7, 8, 9, true);
        add(10, 10, 9);    // кость
        add(9, 13, 3);     // череп
        add(5, 10, 3, true); // колонна
        add(11, 16, 9, true);
    }

    // Вода замедляет движение персонажа.
    bool inWater(sf::Vector2f actorPosition) const {
        if (!flooded || arena) return false;
        const int x = static_cast<int>((actorPosition.x + 32.f - MAP_X) / CELL);
        const int y = static_cast<int>((actorPosition.y + 52.f - MAP_Y) / CELL);
        return x > 0 && x < MAP_W - 1 && y > 0 && y < MAP_H - 1 &&
               !walls[y][x] && (y >= 7 || (x >= 7 && y >= 3));
    }

    // Удар действует только перед героем; декор и двери от удара не разрушаются.
    bool attackProps(sf::Vector2f playerCenter, int direction) {
        bool hit = false;
        const sf::Vector2f facing = direction == 1 ? sf::Vector2f{ 0.f, -1.f } :
            direction == 2 ? sf::Vector2f{ -1.f, 0.f } :
            direction == 3 ? sf::Vector2f{ 1.f, 0.f } : sf::Vector2f{ 0.f, 1.f };
        for (Prop& p : props) {
            if (p.index != 0 && p.index != 2 && p.index != 7) continue;
            if (p.breaking || p.destroyed) continue;
            sf::Vector2f offset = cellPosition(p.x, p.y) +
                sf::Vector2f{ 32.f, 32.f } - playerCenter;
            const float distance = lengthOf(offset);
            if (distance > 94.f || distance < 0.01f) continue;
            if ((offset.x * facing.x + offset.y * facing.y) / distance < 0.35f)
                continue;
            p.breaking = true;
            p.animationTime = 0.f;
            hit = true;
        }
        return hit;
    }

    // Открываем или закрываем ближайшую доступную дверь.
    DoorAction toggleNearbyDoor(sf::Vector2f playerCenter) {
        Prop* nearest = nullptr;
        float nearestDistance = 95.f;
        for (Prop& p : props) {
            if (p.index != 4 || p.opening || p.closing) continue;
            const float distance = lengthOf(cellPosition(p.x, p.y) +
                sf::Vector2f{ 32.f, 32.f } - playerCenter);
            if (distance < nearestDistance) {
                nearest = &p;
                nearestDistance = distance;
            }
        }
        if (nearest) {
            const bool closing = nearest->opened;
            if (closing) nearest->closing = true;
            else nearest->opening = true;
            nearest->animationTime = 0.f;
            return closing ? DoorAction::Closing : DoorAction::Opening;
        }
        return DoorAction::None;
    }

    // Обновляем двери, разрушение предметов и выпадение добычи.
    void update(float dt, std::mt19937& random, std::vector<Loot>& loot,
                const std::vector<sf::Vector2f>& actorPositions) {
        waterTime += dt;
        std::uniform_int_distribution<int> roll(1, 100);
        std::uniform_int_distribution<int> coinCount(1, 3);
        for (Prop& p : props) {
            if (!p.breaking && !p.opening && !p.closing) continue;
            p.animationTime += dt;
            // Проход открывается при появлении четвёртого кадра анимации двери.
            if (p.opening && p.animationTime >= DOOR_ANIMATION_LENGTH * 0.8f)
                obstacles[p.y][p.x] = false;
            if (p.opening && p.animationTime >= DOOR_ANIMATION_LENGTH) {
                p.opening = false;
                p.opened = true;
                obstacles[p.y][p.x] = false;
            }
            if (p.closing && p.animationTime >= DOOR_ANIMATION_LENGTH) {
                const sf::Vector2f doorPosition = cellPosition(p.x, p.y);
                bool occupied = false;
                for (sf::Vector2f actor : actorPositions) {
                    const float left = actor.x + 14.f;
                    const float top = actor.y + 43.f;
                    if (left < doorPosition.x + CELL && left + 36.f > doorPosition.x &&
                        top < doorPosition.y + CELL && top + 18.f > doorPosition.y) {
                        occupied = true;
                        break;
                    }
                }
                if (occupied) {
                    // Закрываем проход только после того, как все покинут дверной проём.
                    p.animationTime = DOOR_ANIMATION_LENGTH * 0.78f;
                } else {
                    p.closing = false;
                    p.opened = false;
                    obstacles[p.y][p.x] = true;
                }
            }
            if (p.breaking && p.animationTime >= PROP_ANIMATION_LENGTH) {
                p.breaking = false;
                p.destroyed = true;
                obstacles[p.y][p.x] = false;
                if (p.index == 0 || p.index == 2) {
                    sf::Vector2f center = cellPosition(p.x, p.y) +
                        sf::Vector2f{ 32.f, 32.f };
                    if (roll(random) <= 65) {
                        const int count = coinCount(random);
                        for (int i = 0; i < count; ++i)
                            loot.push_back({ Loot::Kind::Coin,
                                center + sf::Vector2f{
                                    (i - (count - 1) * 0.5f) * 18.f, 7.f } });
                    }
                    if (roll(random) <= 12)
                        loot.push_back({ Loot::Kind::Potion,
                            center + sf::Vector2f{ 0.f, -12.f } });
                }
            }
        }
    }

    // Проверяем занятую клетку карты.
    bool blocked(int x, int y) const {
        if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) return true;
        return walls[y][x] || obstacles[y][x];
    }

    // Проверяем прямую видимость между двумя точками.
    bool canSee(sf::Vector2f from, sf::Vector2f to) const {
        const sf::Vector2f difference = to - from;
        const int steps = std::max(1, static_cast<int>(lengthOf(difference) / 16.f));
        for (int i = 1; i < steps; ++i) {
            const float t = static_cast<float>(i) / steps;
            const sf::Vector2f sample = from + difference * t;
            const int x = static_cast<int>(std::floor((sample.x - MAP_X) / CELL));
            const int y = static_cast<int>(std::floor((sample.y - MAP_Y) / CELL));
            if (blocked(x, y)) return false;
        }
        return true;
    }

    bool canStand(sf::Vector2f position) const {
        // Столкновение только ступнями: голова может перекрывать декорации.
        sf::FloatRect feet({ position.x + 14.f, position.y + 43.f },
                           { 36.f, 18.f });
        const int minX = static_cast<int>(std::floor((feet.position.x - MAP_X) / CELL));
        const int minY = static_cast<int>(std::floor((feet.position.y - MAP_Y) / CELL));
        const int maxX = static_cast<int>(std::floor(
            (feet.position.x + feet.size.x - 0.01f - MAP_X) / CELL));
        const int maxY = static_cast<int>(std::floor(
            (feet.position.y + feet.size.y - 0.01f - MAP_Y) / CELL));
        for (int y = minY; y <= maxY; ++y)
            for (int x = minX; x <= maxX; ++x)
                if (blocked(x, y)) return false;
        return true;
    }

    // Первый шаг кратчайшего пути к герою по свободным клеткам.
    sf::Vector2f nextStep(sf::Vector2f from, sf::Vector2f to) const {
        auto cell = [](sf::Vector2f p) {
            int x = static_cast<int>(std::floor((p.x + 32.f - MAP_X) / CELL));
            int y = static_cast<int>(std::floor((p.y + 52.f - MAP_Y) / CELL));
            return y * MAP_W + x;
        };
        const int start = cell(from);
        const int goal = cell(to);
        if (start < 0 || goal < 0 || start >= MAP_W * MAP_H ||
            goal >= MAP_W * MAP_H) return from;
        if (start == goal) return to;

        std::array<int, MAP_W * MAP_H> parent;
        parent.fill(-1);
        std::queue<int> queue;
        queue.push(start);
        parent[start] = start;
        while (!queue.empty() && parent[goal] == -1) {
            const int current = queue.front();
            queue.pop();
            int x = current % MAP_W;
            int y = current / MAP_W;
            for (auto [nx, ny] : { std::pair{x + 1, y}, {x - 1, y},
                                   {x, y + 1}, {x, y - 1} }) {
                if (blocked(nx, ny)) continue;
                const int n = ny * MAP_W + nx;
                if (parent[n] != -1) continue;
                parent[n] = current;
                queue.push(n);
            }
        }
        if (parent[goal] == -1) return from;
        int step = goal;
        while (parent[step] != start) step = parent[step];
        return cellPosition(step % MAP_W, step / MAP_W);
    }

    // Рисуем пол, стены, воду, декор и интерактивные объекты.
    void draw(sf::RenderWindow& window, sf::Sprite& floor,
              sf::Sprite& wall, sf::Sprite& prop,
              sf::Sprite& barrel, sf::Sprite& crate,
              sf::Sprite& stone, sf::Sprite& door) const {
        // Атласы содержат сетку 4 × 4; ширина нового рисунка — 1254 пикселя.
        // Границы клеток вычисляем отдельно, чтобы избежать швов и смещения.
        const int atlasSize = flooded ? 1254 : 256;
        auto atlasCell = [atlasSize](sf::Sprite& sprite, int index) {
            const int x0 = (index % 4) * atlasSize / 4;
            const int x1 = (index % 4 + 1) * atlasSize / 4;
            const int y0 = (index / 4) * atlasSize / 4;
            const int y1 = (index / 4 + 1) * atlasSize / 4;
            sprite.setTextureRect(sf::IntRect(
                { x0, y0 }, { x1 - x0, y1 - y0 }));
            sprite.setScale({ CELL / static_cast<float>(x1 - x0),
                              CELL / static_cast<float>(y1 - y0) });
        };
        for (int y = 0; y < MAP_H; ++y) {
            for (int x = 0; x < MAP_W; ++x) {
                unsigned hash = (static_cast<unsigned>(x) * 73856093u) ^
                                (static_cast<unsigned>(y) * 19349663u) ^ 5211u;
                int index = hash % 10u < 4u ? 0 : (hash / 10u) % 16u;
                atlasCell(floor, index);
                floor.setPosition(cellPosition(x, y));
                floor.setColor(arena ? sf::Color(118, 106, 128) : sf::Color::White);
                window.draw(floor);
                if (flooded && !arena && !walls[y][x] &&
                    (y >= 7 || (x >= 7 && y >= 3))) {
                    sf::RectangleShape water({ 64.f, 64.f });
                    water.setPosition(cellPosition(x, y));
                    water.setFillColor(sf::Color(32, 51, 56, 24));
                    window.draw(water);
                    if ((x + y * 3) % 9 == 0) {
                        sf::RectangleShape glint({ 12.f, 1.f });
                        glint.setPosition(cellPosition(x, y) + sf::Vector2f{
                            9.f + 4.f * std::sin(waterTime * 1.8f + x), 22.f });
                        glint.setFillColor(sf::Color(112, 138, 137, 48));
                        window.draw(glint);
                    }
                }
            }
        }
        for (int y = 0; y < MAP_H; ++y) {
            for (int x = 0; x < MAP_W; ++x) {
                if (!walls[y][x]) continue;
                bool h = (x > 0 && walls[y][x - 1]) ||
                         (x + 1 < MAP_W && walls[y][x + 1]);
                bool v = (y > 0 && walls[y - 1][x]) ||
                         (y + 1 < MAP_H && walls[y + 1][x]);
                int index = h && v ? 10 : h ? 0 : 4;
                atlasCell(wall, index);
                wall.setPosition(cellPosition(x, y));
                wall.setColor(arena ? sf::Color(150, 133, 155) : sf::Color::White);
                window.draw(wall);
            }
        }
        for (const Prop& p : props) {
            if (p.destroyed) continue;
            if (p.index == 4) {
                const float progress = p.closing ? 1.f - std::clamp(
                    p.animationTime / DOOR_ANIMATION_LENGTH, 0.f, 1.f) :
                    p.opened ? 1.f : p.opening ? std::clamp(
                    p.animationTime / DOOR_ANIMATION_LENGTH, 0.f, 1.f) : 0.f;
                const int frame = std::min(static_cast<int>(progress * 5.f), 4);
                door.setTextureRect(sf::IntRect(
                    { frame * 434 + 24, 115 }, { 386, 480 }));
                door.setColor(sf::Color::White);
                door.setPosition(cellPosition(p.x, p.y));
                window.draw(door);
                continue;
            }
            if (p.opened) continue;
            if (p.index == 0 || p.index == 2 || p.index == 7) {
                const int frame = p.breaking ? std::min(
                    static_cast<int>(p.animationTime * 5.f /
                                     PROP_ANIMATION_LENGTH), 4) : 0;
                sf::Sprite& breakable = p.index == 0 ? barrel :
                    p.index == 2 ? crate : stone;
                breakable.setTextureRect(sf::IntRect(
                    { frame * CELL, 0 }, { CELL, CELL }));
                breakable.setPosition(cellPosition(p.x, p.y));
                window.draw(breakable);
                continue;
            }
            atlasCell(prop, p.index);
            prop.setColor(sf::Color::White);
            prop.setOrigin({ 0.f, 0.f });
            prop.setPosition(cellPosition(p.x, p.y));
            window.draw(prop);
        }
        prop.setColor(sf::Color::White);
        prop.setOrigin({ 0.f, 0.f });
        prop.setScale({ 1.f, 1.f });
    }
};

