#pragma once

// Баланс улучшений и покупки. Не зависит от графики и звука.
struct PlayerProgress {
    static constexpr int baseHP = 100;
    static constexpr int maxRank = 5;
    int damageRank = 0;
    int healthRank = 0;

    int maxHP() const { return baseHP + healthRank * 25; }
    int bonusDamage() const { return damageRank * 3; }
    int damageCost() const { return 5 + damageRank * 5; }
    int healthCost() const { return 5 + healthRank * 5; }

    // Сначала проверяем лимит и кошелёк, затем списываем монеты.
    bool buy(bool health, int& coins, int& hp) {
        int& rank = health ? healthRank : damageRank;
        const int cost = health ? healthCost() : damageCost();
        if (rank >= maxRank || coins < cost) return false;
        coins -= cost;
        ++rank;
        if (health) hp += 25; // Добавленные ячейки здоровья сразу заполнены.
        return true;
    }
};
