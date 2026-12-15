#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <vector>

// Краткая справка о курсовом проекте; текст готовится один раз при запуске.
class AboutScreen {
public:
    AboutScreen(const sf::Font& font, const sf::Font& headingFont)
        : title_(headingFont, L"\u041E \u041D\u0410\u0421", 32),
          subtitle_(font, L"Roguelike OveR \u00B7 \u041A\u0443\u0440\u0441\u043E\u0432\u043E\u0439 \u043F\u0440\u043E\u0435\u043A\u0442", 18),
          backLabel_(headingFont, L"\u0412\u0415\u0420\u041D\u0423\u0422\u042C\u0421\u042F", 21) {
        panel_.setSize({ 870.f, 660.f });
        panel_.setPosition({ 165.f, 70.f });
        panel_.setFillColor(sf::Color(17, 23, 22, 248));
        panel_.setOutlineColor(sf::Color(158, 114, 63));
        panel_.setOutlineThickness(3.f);

        title_.setFillColor(sf::Color(240, 214, 168));
        title_.setLetterSpacing(1.12f);
        center(title_, { 600.f, 121.f });
        subtitle_.setFillColor(sf::Color(187, 203, 176));
        center(subtitle_, { 600.f, 165.f });

        struct Section { const wchar_t* heading; const wchar_t* body; };
        const std::array<Section, 5> sections{{
            { L"\u0422\u0415\u041C\u0410", L"\u0420\u0430\u0437\u0440\u0430\u0431\u043E\u0442\u043A\u0430 \u0434\u0432\u0443\u0445\u043C\u0435\u0440\u043D\u043E\u0439 \u0438\u0433\u0440\u044B \u00ABRoguelike OveR\u00BB\n"
                       L"\u043D\u0430 \u044F\u0437\u044B\u043A\u0435 C++ \u0441 \u0438\u0441\u043F\u043E\u043B\u044C\u0437\u043E\u0432\u0430\u043D\u0438\u0435\u043C \u0431\u0438\u0431\u043B\u0438\u043E\u0442\u0435\u043A\u0438 SFML." },
            { L"\u0426\u0415\u041B\u042C", L"\u0421\u043E\u0437\u0434\u0430\u0442\u044C \u0438\u0433\u0440\u0443 \u0441 \u0442\u0440\u0435\u043C\u044F \u0443\u0440\u043E\u0432\u043D\u044F\u043C\u0438, \u0441\u0440\u0430\u0436\u0435\u043D\u0438\u044F\u043C\u0438\n"
                       L"\u0438 \u0440\u0430\u0437\u0432\u0438\u0442\u0438\u0435\u043C \u043F\u0435\u0440\u0441\u043E\u043D\u0430\u0436\u0430." },
            { L"\u0417\u0410\u0414\u0410\u0427\u0418", L"\u0421\u043F\u0440\u043E\u0435\u043A\u0442\u0438\u0440\u043E\u0432\u0430\u0442\u044C \u0438\u0433\u0440\u043E\u0432\u044B\u0435 \u043E\u0431\u044A\u0435\u043A\u0442\u044B \u0438 \u0443\u0440\u043E\u0432\u043D\u0438; \u0440\u0435\u0430\u043B\u0438\u0437\u043E\u0432\u0430\u0442\u044C\n"
                         L"\u0443\u043F\u0440\u0430\u0432\u043B\u0435\u043D\u0438\u0435, \u0431\u043E\u0439 \u0438 \u0443\u043B\u0443\u0447\u0448\u0435\u043D\u0438\u044F; \u043F\u0440\u043E\u0432\u0435\u0440\u0438\u0442\u044C \u0440\u0430\u0431\u043E\u0442\u0443 \u0438\u0433\u0440\u044B." },
            { L"\u0410\u041A\u0422\u0423\u0410\u041B\u042C\u041D\u041E\u0421\u0422\u042C", L"\u0420\u0430\u0437\u0440\u0430\u0431\u043E\u0442\u043A\u0430 \u0438\u0433\u0440\u044B \u043F\u043E\u0437\u0432\u043E\u043B\u044F\u0435\u0442 \u043F\u0440\u0438\u043C\u0435\u043D\u0438\u0442\u044C \u043D\u0430 \u043F\u0440\u0430\u043A\u0442\u0438\u043A\u0435 \u041E\u041E\u041F,\n"
                              L"\u0440\u0430\u0431\u043E\u0442\u0443 \u0441 \u0433\u0440\u0430\u0444\u0438\u043A\u043E\u0439, \u0430\u043D\u0438\u043C\u0430\u0446\u0438\u0435\u0439 \u0438 \u043E\u0431\u0440\u0430\u0431\u043E\u0442\u043A\u043E\u0439 \u0441\u043E\u0431\u044B\u0442\u0438\u0439." },
            { L"\u041E\u0411\u042A\u0415\u041A\u0422 \u0418\u0421\u0421\u041B\u0415\u0414\u041E\u0412\u0410\u041D\u0418\u042F", L"\u0412\u0437\u0430\u0438\u043C\u043E\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u0435 \u043F\u0435\u0440\u0441\u043E\u043D\u0430\u0436\u0435\u0439 \u0438 \u043E\u0431\u044A\u0435\u043A\u0442\u043E\u0432 \u0438\u0433\u0440\u043E\u0432\u043E\u0433\u043E \u043C\u0438\u0440\u0430\n"
                                     L"\u0432 \u043E\u0434\u043D\u043E\u043F\u043E\u043B\u044C\u0437\u043E\u0432\u0430\u0442\u0435\u043B\u044C\u0441\u043A\u043E\u0439 \u0434\u0432\u0443\u0445\u043C\u0435\u0440\u043D\u043E\u0439 \u0438\u0433\u0440\u0435." }
        }};
        sections_.reserve(sections.size() * 2);
        float y = 202.f;
        for (const Section& section : sections) {
            sf::Text heading(font, section.heading, 18);
            heading.setStyle(sf::Text::Bold);
            heading.setFillColor(sf::Color(207, 163, 99));
            heading.setPosition({ 210.f, y });
            sections_.push_back(heading);

            sf::Text body(font, section.body, 20);
            body.setLineSpacing(1.1f);
            body.setFillColor(sf::Color(223, 222, 202));
            body.setPosition({ 210.f, y + 25.f });
            sections_.push_back(body);
            y += 88.f;
        }

        backButton_.setSize({ 310.f, 58.f });
        backButton_.setPosition({ 445.f, 650.f });
        backLabel_.setLetterSpacing(1.08f);
        backLabel_.setFillColor(sf::Color(245, 226, 184));
        backLabel_.setOutlineColor(sf::Color(19, 17, 14));
        backLabel_.setOutlineThickness(1.5f);
        center(backLabel_, { 600.f, 679.f });
    }

    void draw(sf::RenderTarget& target) const {
        target.draw(panel_);
        target.draw(title_);
        target.draw(subtitle_);
        for (const sf::Text& text : sections_) target.draw(text);
    }

    const sf::RectangleShape& backButton() const { return backButton_; }
    const sf::Text& backLabel() const { return backLabel_; }

private:
    static void center(sf::Text& text, sf::Vector2f position) {
        text.setOrigin(text.getLocalBounds().getCenter());
        text.setPosition(position);
    }

    sf::RectangleShape panel_, backButton_;
    sf::Text title_, subtitle_, backLabel_;
    std::vector<sf::Text> sections_;
};
