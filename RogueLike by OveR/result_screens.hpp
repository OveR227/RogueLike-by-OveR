#pragma once
#include "ui.hpp"
#include "progression.hpp"

// Общая типографика экранов привала и завершения приключения.
inline void resultLine(sf::RenderWindow& window, const sf::Font& font,
                       const sf::String& value, unsigned size, float y,
                       sf::Color color = sf::Color(235, 217, 181)) {
    sf::Text text(font, value, size);
    text.setFillColor(color);
    fitText(text, 1000.f);
    text.setOrigin(text.getLocalBounds().getCenter());
    text.setPosition({600.f, y});
    window.draw(text);
}

// Магазин появляется только после успешного прохождения глав I и II.
inline void drawUpgradeScreen(sf::RenderWindow& window, const sf::Font& font,
                              const sf::Font& titleFont, const PlayerProgress& progress,
                              int coins, int hp, int stage, const sf::String& message) {
    sf::RectangleShape shade({SCREEN_W, SCREEN_H});
    shade.setFillColor(sf::Color(10, 20, 22, 247));
    window.draw(shade);
    resultLine(window, titleFont, L"\u041F\u0420\u0418\u0412\u0410\u041B \u041F\u0415\u0420\u0415\u0414 \u0422\u042C\u041C\u041E\u0419", 40, 175.f);
    resultLine(window, font, L"\u0413\u043B\u0430\u0432\u0430 " + std::to_wstring(stage) + L" \u043F\u0440\u043E\u0439\u0434\u0435\u043D\u0430", 23, 245.f);
    resultLine(window, font, L"\u041C\u043E\u043D\u0435\u0442\u044B: " + std::to_wstring(coins) +
        L"     \u0417\u0434\u043E\u0440\u043E\u0432\u044C\u0435: " + std::to_wstring(hp) + L" / " + std::to_wstring(progress.maxHP()), 23, 300.f);
    resultLine(window, font, L"[1] \u0423\u0440\u043E\u043D +3   |   " +
        (progress.damageRank >= PlayerProgress::maxRank ? std::wstring(L"\u041C\u0410\u041A\u0421\u0418\u041C\u0423\u041C") :
         std::to_wstring(progress.damageCost()) + L" \u043C\u043E\u043D\u0435\u0442") +
        L"   |   \u0411\u043E\u043D\u0443\u0441: +" + std::to_wstring(progress.bonusDamage()), 24, 385.f);
    resultLine(window, font, L"[2] \u041C\u0430\u043A\u0441\u0438\u043C\u0443\u043C HP +25   |   " +
        (progress.healthRank >= PlayerProgress::maxRank ? std::wstring(L"\u041C\u0410\u041A\u0421\u0418\u041C\u0423\u041C") :
         std::to_wstring(progress.healthCost()) + L" \u043C\u043E\u043D\u0435\u0442"), 24, 445.f);
    resultLine(window, font, message, 20, 510.f, sf::Color(218, 179, 105));
    resultLine(window, font, L"Enter \u2014 \u0434\u0430\u043B\u044C\u0448\u0435 (\u043C\u043E\u0436\u043D\u043E \u0431\u0435\u0437 \u043F\u043E\u043A\u0443\u043F\u043A\u0438)", 23, 590.f);
    resultLine(window, font, L"R \u2014 \u043F\u043E\u0432\u0442\u043E\u0440\u0438\u0442\u044C \u0433\u043B\u0430\u0432\u0443   \u00B7   Esc \u2014 \u0433\u043B\u0430\u0432\u043D\u043E\u0435 \u043C\u0435\u043D\u044E", 20, 640.f);
}

// Финальная заставка использует существующий фон и плавное появление текста.
inline void drawEnding(sf::RenderWindow& window, const sf::Font& font,
                       const sf::Font& titleFont, int coins, float time) {
    sf::RectangleShape shade({SCREEN_W, SCREEN_H});
    shade.setFillColor(sf::Color(8, 18, 22, 215));
    window.draw(shade);
    const auto alpha = static_cast<unsigned char>(255.f * std::min(1.f, time / 2.f));
    const sf::Color ink(242, 219, 166, alpha);
    resultLine(window, titleFont, L"\u041A\u041E\u041D\u0415\u0426 \u0418\u0413\u0420\u042B", 62, 260.f, ink);
    resultLine(window, font, L"\u0428\u0430\u0434\u043E\u0443 \u0424\u0438\u043D\u0434 \u043F\u043E\u0432\u0435\u0440\u0436\u0435\u043D. \u041F\u043E\u0441\u043B\u0435\u0434\u043D\u044F\u044F \u043F\u0435\u0447\u0430\u0442\u044C \u0440\u0430\u0437\u0440\u0443\u0448\u0435\u043D\u0430.", 25, 365.f, ink);
    resultLine(window, font, L"\u0422\u044C\u043C\u0430 \u043E\u0442\u0441\u0442\u0443\u043F\u0438\u043B\u0430. \u0422\u0432\u043E\u0439 \u043F\u0443\u0442\u044C \u0441\u043A\u0432\u043E\u0437\u044C \u0441\u043A\u043B\u0435\u043F \u0437\u0430\u0432\u0435\u0440\u0448\u0451\u043D.", 23, 415.f, ink);
    resultLine(window, font, L"\u041E\u0441\u0442\u0430\u043B\u043E\u0441\u044C \u043C\u043E\u043D\u0435\u0442: " + std::to_wstring(coins), 22, 490.f, ink);
    resultLine(window, font, L"\u0421\u043F\u0430\u0441\u0438\u0431\u043E \u0437\u0430 \u0438\u0433\u0440\u0443", 26, 550.f, ink);
    resultLine(window, font, L"R \u2014 \u043D\u043E\u0432\u043E\u0435 \u043F\u0440\u0438\u043A\u043B\u044E\u0447\u0435\u043D\u0438\u0435   \u00B7   Esc \u2014 \u0433\u043B\u0430\u0432\u043D\u043E\u0435 \u043C\u0435\u043D\u044E", 21, 650.f, ink);
}
