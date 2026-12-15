#include "progression.hpp"
#include "result_screens.hpp"
#include "enemies.hpp"
#include "boss.hpp"
#include "ui.hpp"
#include "about_screen.hpp"
#include "audio.hpp"
#include <iostream>
#include <optional>
#include <string>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#ifdef _MSC_VER
#pragma comment(lib, "User32.lib")
#endif
#endif

void startupError(const std::string& message) {
    std::cerr << message << '\n';
#ifdef _WIN32
    MessageBoxA(nullptr, message.c_str(), "Dungeon - startup error",
                MB_OK | MB_ICONERROR);
#endif
}

int main() {
    // Окно и ресурсы.
    sf::RenderWindow window(sf::VideoMode({ 1200, 800 }),
                            sf::String(L"\u041C\u0448\u0438\u0441\u0442\u044B\u0439 \u0441\u043A\u043B\u0435\u043F"));
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false); // Одно нажатие — одна покупка.
    sf::View gameView(sf::FloatRect({ 0.f, 0.f }, { SCREEN_W, SCREEN_H }));
    updateView(window, gameView);
    sf::Texture floorTexture, wallTexture, propTexture;
    sf::Texture catacombFloorTexture, catacombWallTexture, catacombPropTexture;
    sf::Texture heroTexture, goblinTexture, spiderTexture, effectsTexture;
    sf::Texture drownedTexture, wispTexture, guardianTexture, shadowTexture, combatFXTexture;
    sf::Texture barrelTexture, crateTexture, stoneTexture, doorTexture;
    sf::Texture coinTexture, potionTexture;
    sf::Texture hudCoinTexture;
    sf::Texture playerBarTexture, enemyBarTexture;
    sf::Texture menuBackgroundTexture, menuFrameTexture;
    sf::Texture buttonNormalTexture, buttonHoverTexture;
    sf::Texture pauseIconTexture, settingsIconTexture;
    sf::Texture loadingBackgroundTexture, loadingBarEmptyTexture;
    sf::Texture loadingBarFullTexture;
    auto load = [](sf::Texture& texture, const char* path) {
        if (!texture.loadFromFile(path)) {
            startupError(std::string("Cannot load ") + path +
                         ". Check that the file exists and opens as an image.");
            return false;
        }
        texture.setSmooth(false);
        return true;
    };
    if (!load(loadingBackgroundTexture, "assets/loading_background.png") ||
        !load(loadingBarEmptyTexture, "assets/loading_bar_empty.png") ||
        !load(loadingBarFullTexture, "assets/loading_bar_full.png")) return 1;
    sf::Sprite loadingBackground(loadingBackgroundTexture);
    sf::Sprite loadingEmpty(loadingBarEmptyTexture);
    sf::Sprite loadingFull(loadingBarFullTexture);
    loadingBackground.setScale({ SCREEN_W / 1672.f, SCREEN_H / 941.f });
    loadingEmpty.setPosition({ 350.f, 670.f });
    loadingEmpty.setScale({ 500.f / 2172.f, 85.f / 724.f });
    loadingFull.setPosition({ 350.f, 670.f });
    loadingFull.setScale({ 500.f / 2172.f, 85.f / 724.f });
    int loadedAssets = 0;
    auto loadRequired = [&](sf::Texture& texture, const char* path) {
        if (!load(texture, path)) return false;
        ++loadedAssets;
        const int sourceWidth = std::clamp(loadedAssets * 2172 / 26, 1, 2172);
        loadingFull.setTextureRect(sf::IntRect(
            { 0, 0 }, { sourceWidth, 724 }));
        window.clear();
        window.draw(loadingBackground);
        window.draw(loadingEmpty);
        window.draw(loadingFull);
        // Показываем полностью подготовленный кадр.
        window.display();
        return true;
    };
    if (!loadRequired(floorTexture, "assets/dungeon_floor.png") ||
        !loadRequired(wallTexture, "assets/dungeon_walls.png") ||
        !loadRequired(propTexture, "assets/dungeon_props.png") ||
        !loadRequired(heroTexture, "assets/hero.png") ||
        !loadRequired(goblinTexture, "assets/goblin.png") ||
        !loadRequired(spiderTexture, "assets/spider.png") ||
        !loadRequired(barrelTexture, "assets/barrel.png") ||
        !loadRequired(crateTexture, "assets/crate.png") ||
        !loadRequired(stoneTexture, "assets/stone.png") ||
        !loadRequired(doorTexture, "assets/door_opening.png") ||
        !loadRequired(coinTexture, "assets/coin.png") ||
        !loadRequired(potionTexture, "assets/potion.png") ||
        !loadRequired(hudCoinTexture, "assets/coin_hud.png") ||
        !loadRequired(playerBarTexture, "assets/player_hp_bar.png") ||
        !loadRequired(enemyBarTexture, "assets/enemy_hp_bar.png") ||
        !loadRequired(menuBackgroundTexture, "assets/menu_background.png") ||
        !loadRequired(menuFrameTexture, "assets/menu_frame.png") ||
        !loadRequired(buttonNormalTexture, "assets/button_normal.png") ||
        !loadRequired(buttonHoverTexture, "assets/button_hover.png") ||
        !loadRequired(pauseIconTexture, "assets/pause_icon.png") ||
        !loadRequired(settingsIconTexture, "assets/settings_icon.png") ||
        !loadRequired(catacombFloorTexture, "assets/catacomb_floor.png") ||
        !loadRequired(catacombWallTexture, "assets/catacomb_walls.png") ||
        !loadRequired(catacombPropTexture, "assets/catacomb_props.png") ||
        !loadRequired(drownedTexture, "assets/drowned_guard.png") ||
        !loadRequired(wispTexture, "assets/wisp.png") ||
        !loadRequired(guardianTexture, "assets/seal_guardian.png") ||
        !loadRequired(shadowTexture, "assets/shadow_fiend.png") ||
        !loadRequired(combatFXTexture, "assets/combat_fx.png")) return 1;
    const bool effectsLoaded = load(effectsTexture, "assets/effects.png");

    sf::Font font;
    if (!font.openFromFile("assets/font.ttf")) {
        startupError("Cannot load assets/font.ttf");
        return 1;
    }
    sf::Font headingFont;
    if (!headingFont.openFromFile("assets/heading.ttf")) {
        startupError("Missing assets/heading.ttf");
        return 1;
    }
    GameAudio audio;

    // Три главы: склеп, катакомбы и арена Хранителя.
    int stage = 1;
    BossEncounter bossEncounter;
    Level level;
    sf::Sprite floor(floorTexture), wall(wallTexture), prop(propTexture);
    sf::Sprite catacombFloor(catacombFloorTexture);
    sf::Sprite catacombWall(catacombWallTexture);
    sf::Sprite catacombProp(catacombPropTexture);
    sf::Sprite player(heroTexture);
    std::vector<Enemy> enemies;
    enemies.reserve(8);
    sf::Sprite slash(effectsTexture), impactSprite(effectsTexture);
    sf::Sprite barrel(barrelTexture), crate(crateTexture), stone(stoneTexture);
    sf::Sprite door(doorTexture);
    door.setScale({ CELL / 386.f, CELL / 480.f });
    sf::Sprite coin(coinTexture), potion(potionTexture);
    sf::Sprite playerBar(playerBarTexture), playerFill(playerBarTexture);
    sf::Sprite enemyBar(enemyBarTexture), enemyFill(enemyBarTexture);
    playerBar.setTextureRect(sf::IntRect({ 0, 0 }, { 252, 68 }));
    enemyBar.setTextureRect(sf::IntRect({ 0, 0 }, { 120, 30 }));
    for (sf::Sprite* item : { &coin, &potion }) {
        item->setOrigin({ 32.f, 32.f });
        item->setScale({ 0.65f, 0.65f });
    }
    slash.setOrigin({ 32.f, 32.f });
    impactSprite.setOrigin({ 32.f, 32.f });
    slash.setScale({ 1.5f, 1.5f });
    impactSprite.setScale({ 1.3f, 1.3f });

    // Прогресс забега и снимок на начало главы для честного повтора.
    PlayerProgress progress, stageStartProgress;
    sf::String shopMessage;
    float endingTime = 0.f;
    Animation heroAnim;
    int playerHP = 100;
    bool secondWave = false;
    int catacombWave = 1;
    bool exitUnlocked = false, escaped = false;
    float waveDelay = 0.f;
    int stageStartCoins = 0;
    float waveNoticeTime = 0.f;
    bool doorKeyHeld = false;
    bool slashPlaying = false;
    float slashTime = 0.f, playerAttackCooldown = 0.5f;
    float lootAnimationTime = 0.f;
    int slashDirection = 0;
    std::vector<Impact> impacts;
    std::vector<CombatEvent> combatEvents;
    std::vector<EnemyProjectile> projectiles;
    std::vector<Loot> loot;
    std::mt19937 random(std::random_device{}());
    int coins = 0;
    bool mainMenuOpen = true;
    bool paused = false;
    bool settingsOpen = false;
    bool aboutOpen = false;
    float footstepClock = 0.f;
    int footstepIndex = 0;

        // Восстанавливаем начало текущей главы, включая снимок покупок.
    auto restart = [&] {
        progress = stage == 1 ? PlayerProgress{} : stageStartProgress;
        shopMessage = L"\u0412\u044B\u0431\u0435\u0440\u0438 \u0443\u043B\u0443\u0447\u0448\u0435\u043D\u0438\u0435 \u043A\u043B\u0430\u0432\u0438\u0448\u0435\u0439 1 \u0438\u043B\u0438 2";
        endingTime = 0.f;
        level = Level{ stage >= 2, stage == 3 };
        bossEncounter = BossEncounter{};
        enemies.clear();
        populateStageEnemies(enemies, stage, goblinTexture, spiderTexture,
                             drownedTexture, wispTexture, guardianTexture, shadowTexture);
        loot.clear();
        projectiles.clear();
        coins = stage >= 2 ? stageStartCoins : 0;
        lootAnimationTime = 0.f;
        player.setPosition(stage == 3 ? cellPosition(9, 9) :
            stage == 1 ? cellPosition(3, 3) : cellPosition(2, 2));
        resetEnemies(enemies);
        catacombWave = 1;
        exitUnlocked = escaped = false;
        waveDelay = 0.f;
        if (stage == 2) {
            loot.push_back({Loot::Kind::Potion, cellPosition(4, 3) + sf::Vector2f{32.f,32.f}});
            loot.push_back({Loot::Kind::Potion, cellPosition(11, 8) + sf::Vector2f{32.f,32.f}});
        }
        if (stage == 3) {
            loot.push_back({Loot::Kind::Potion, cellPosition(2, 6) + sf::Vector2f{32.f,32.f}});
            loot.push_back({Loot::Kind::Potion, cellPosition(15, 6) + sf::Vector2f{32.f,32.f}});
        }
        heroAnim = Animation{};
        heroAnim.apply(player);
        player.setColor(sf::Color::White);
        playerHP = progress.maxHP();
        secondWave = false;
        waveNoticeTime = 0.f;
        footstepClock = 0.f;
        footstepIndex = 0;
        doorKeyHeld = false;
        playerAttackCooldown = 0.5f;
        slashPlaying = false;
        impacts.clear();
        combatEvents.clear();
        audio.restartMusic();
    };
    restart();

    // Надписи и меню.
    sf::Text playerText(font), coinsText(font), enemyText(font);
    sf::Text gameOver(font), levelDone(font);
    sf::Text menuTitle(font), menuSubtitle(font), chapterText(font);
    sf::Text controlsText(font), doorHintText(font), resultHint(font);
    sf::Text playLabel(font), aboutLabel(font), quitLabel(font), backLabel(font);
    const AboutScreen aboutScreen(font, headingFont);
    playerText.setCharacterSize(17);
    playerText.setFillColor(sf::Color(246, 232, 202));
    playerText.setOutlineColor(sf::Color(18, 12, 13));
    playerText.setOutlineThickness(1.f);
    coinsText.setCharacterSize(19);
    coinsText.setFillColor(sf::Color(231, 196, 112));
    coinsText.setPosition({ 84.f, 105.f });
    coinsText.setOutlineColor(sf::Color(12, 16, 15));
    coinsText.setOutlineThickness(1.f);
    enemyText.setCharacterSize(13);
    enemyText.setFillColor(sf::Color(246, 228, 197));
    enemyText.setOutlineColor(sf::Color(12, 10, 14));
    enemyText.setOutlineThickness(1.f);
    sf::RectangleShape hud({ 272.f, 119.f });
    hud.setFillColor(sf::Color(18, 24, 22, 238));
    hud.setOutlineColor(sf::Color(155, 119, 65));
    hud.setOutlineThickness(2.f);
    hud.setPosition({ 28.f, 22.f });
    sf::Sprite hudCoin(hudCoinTexture);
    hudCoin.setTextureRect(sf::IntRect({ 85, 85 }, { 1084, 1084 }));
    hudCoin.setPosition({ 46.f, 102.f });
    hudCoin.setScale({ 28.f / 1084.f, 28.f / 1084.f });

    auto setCentered = [](sf::Text& text, float x, float y) {
        text.setOrigin(text.getLocalBounds().getCenter());
        text.setPosition({ x, y });
    };
    auto styleHeading = [&](sf::Text& text, unsigned size, sf::Color color) {
        text.setFont(headingFont);
        text.setCharacterSize(size);
        text.setStyle(sf::Text::Regular);
        text.setFillColor(color);
        text.setOutlineColor(sf::Color(12, 16, 15));
        text.setOutlineThickness(1.f);
        text.setLetterSpacing(1.12f);
    };
    gameOver.setString(L"\u041F\u0423\u0422\u042C \u041E\u0411\u041E\u0420\u0412\u0410\u041B\u0421\u042F");
    styleHeading(gameOver, 38, sf::Color(224, 112, 94));
    setCentered(gameOver, 600.f, 358.f);
    levelDone.setString(L"\u0421\u041A\u041B\u0415\u041F \u0423\u0421\u041C\u0418\u0420\u0401\u041D");
    styleHeading(levelDone, 38, sf::Color(211, 187, 136));
    setCentered(levelDone, 600.f, 358.f);
    sf::Text catacombsDone(font), bossDone(font);
    bossDone.setString(L"\u0411\u0415\u0417\u0414\u041D\u0410 \u0423\u041C\u041E\u041B\u041A\u041B\u0410");
    styleHeading(bossDone, 29, sf::Color(211, 187, 136));
    setCentered(bossDone, 600.f, 358.f);
    sf::Text bossName(headingFont), bossPhase(font), bossHealth(font);
    bossName.setString(L"\u0428\u0410\u0414\u041E\u0423 \u0424\u0418\u041D\u0414");
    bossName.setCharacterSize(22);
    bossName.setLetterSpacing(1.15f);
    bossName.setFillColor(sf::Color(224, 194, 154));
    bossName.setOutlineColor(sf::Color(15, 12, 20));
    bossName.setOutlineThickness(1.f);
    setCentered(bossName, 600.f, 79.f);
    bossHealth.setCharacterSize(13);
    bossHealth.setFillColor(sf::Color(244, 227, 204));
    bossPhase.setCharacterSize(17);
    bossPhase.setFillColor(sf::Color(233, 211, 183));
    bossPhase.setOutlineColor(sf::Color(12, 10, 18));
    bossPhase.setOutlineThickness(1.f);
    catacombsDone.setString(L"\u041F\u0415\u0427\u0410\u0422\u042C \u0421\u041D\u042F\u0422\u0410");
    styleHeading(catacombsDone, 31, sf::Color(211, 187, 136));
    setCentered(catacombsDone, 600.f, 358.f);
    resultHint.setString(L"R \u2014 \u043D\u043E\u0432\u0430\u044F \u043F\u043E\u043F\u044B\u0442\u043A\u0430\nEsc \u2014 \u043A \u0433\u043B\u0430\u0432\u043D\u043E\u043C\u0443 \u043C\u0435\u043D\u044E");
    resultHint.setCharacterSize(18);
    resultHint.setFillColor(sf::Color(237, 217, 177));
    setCentered(resultHint, 600.f, 437.f);
    sf::Text nextStageHint(font);
    nextStageHint.setString(L"Enter \u2014 \u0441\u043F\u0443\u0441\u0442\u0438\u0442\u044C\u0441\u044F \u0433\u043B\u0443\u0431\u0436\u0435\nR \u2014 \u043F\u0440\u043E\u0439\u0442\u0438 \u0432\u043D\u043E\u0432\u044C \u00B7 Esc \u2014 \u043C\u0435\u043D\u044E");
    nextStageHint.setCharacterSize(19);
    nextStageHint.setLineSpacing(1.35f);
    nextStageHint.setFillColor(sf::Color(237, 217, 177));
    setCentered(nextStageHint, 600.f, 444.f);
    sf::RectangleShape resultPanel({ 520.f, 210.f });
    resultPanel.setPosition({ 340.f, 300.f });
    resultPanel.setFillColor(sf::Color(17, 23, 22, 245));
    resultPanel.setOutlineColor(sf::Color(158, 114, 63));
    resultPanel.setOutlineThickness(3.f);
    sf::Text waveNotice(font);
    waveNotice.setString(L"\u0418\u0417 \u0422\u042C\u041C\u042B \u0418\u0414\u0423\u0422 \u041D\u041E\u0412\u042B\u0415 \u0421\u0422\u0420\u0410\u0416\u0418");
    styleHeading(waveNotice, 27, sf::Color(244, 205, 140));
    setCentered(waveNotice, 600.f, 152.f);
    sf::Text stageBadge(font);
    stageBadge.setString(L"\u0413\u041B\u0410\u0412\u0410 II  \u00B7  \u0417\u0410\u0422\u041E\u041F\u041B\u0415\u041D\u041D\u042B\u0415 \u041A\u0410\u0422\u0410\u041A\u041E\u041C\u0411\u042B");
    stageBadge.setCharacterSize(16);
    stageBadge.setLetterSpacing(1.05f);
    stageBadge.setFillColor(sf::Color(211, 200, 170));
    stageBadge.setOutlineColor(sf::Color(8, 20, 26));
    stageBadge.setOutlineThickness(2.f);
    setCentered(stageBadge, 710.f, 35.f);
    sf::RectangleShape wavePanel({ 492.f, 70.f });
    wavePanel.setPosition({ 354.f, 117.f });
    wavePanel.setFillColor(sf::Color(17, 23, 22, 217));
    wavePanel.setOutlineColor(sf::Color(144, 102, 57));
    wavePanel.setOutlineThickness(2.f);

    sf::RectangleShape menuDim({ SCREEN_W, SCREEN_H });
    menuDim.setFillColor(sf::Color(7, 12, 12, 195));
    sf::Sprite menuBackground(menuBackgroundTexture), menuFrame(menuFrameTexture);
    sf::Sprite menuButton(buttonNormalTexture), pauseIcon(pauseIconTexture);
    sf::Sprite settingsIcon(settingsIconTexture);
    // Обрезка по центру сохраняет пропорции фона в окне 1200 × 800.
    menuBackground.setTextureRect(sf::IntRect({ 130, 0 }, { 1412, 941 }));
    menuBackground.setScale({ SCREEN_W / 1412.f, SCREEN_H / 941.f });
    menuFrame.setPosition({ 352.f, 100.f });
    menuFrame.setScale({ 496.f / 1086.f, 620.f / 1448.f });
    pauseIcon.setPosition({ 1130.f, 18.f });
    pauseIcon.setScale({ 48.f / 1254.f, 48.f / 1254.f });
    settingsIcon.setPosition({ 1130.f, 84.f });
    settingsIcon.setScale({ 48.f / 1254.f, 48.f / 1254.f });
    sf::RectangleShape playButton({ 310.f, 68.f });
    sf::RectangleShape aboutButton({ 310.f, 68.f });
    sf::RectangleShape quitButton({ 310.f, 68.f });
    sf::RectangleShape backButton({ 310.f, 68.f });
    playButton.setPosition({ 445.f, 340.f });
    aboutButton.setPosition({ 445.f, 418.f });
    quitButton.setPosition({ 445.f, 496.f });
    backButton.setPosition({ 445.f, 566.f });
    chapterText.setString(L"\u0425\u0420\u041E\u041D\u0418\u041A\u0418 \u041F\u041E\u0414\u0417\u0415\u041C\u0415\u041B\u042C\u042F");
    chapterText.setCharacterSize(17);
    chapterText.setLetterSpacing(1.4f);
    chapterText.setFillColor(sf::Color(207, 163, 99));
    setCentered(chapterText, 600.f, 188.f);
    menuTitle.setString(L"\u041C\u0428\u0418\u0421\u0422\u042B\u0419 \u0421\u041A\u041B\u0415\u041F");
    styleHeading(menuTitle, 29, sf::Color(245, 224, 178));
    setCentered(menuTitle, 600.f, 235.f);
    menuSubtitle.setString(L"\u0412 \u0433\u043B\u0443\u0431\u0438\u043D\u0435 \u0435\u0449\u0451 \u0442\u0435\u043F\u043B\u0438\u0442\u0441\u044F \u0441\u0432\u0435\u0442");
    menuSubtitle.setCharacterSize(19);
    menuSubtitle.setFillColor(sf::Color(187, 203, 176));
    setCentered(menuSubtitle, 600.f, 300.f);
    controlsText.setString(L"WASD \u2014 \u0448\u0430\u0433 \u00B7 \u041F\u0440\u043E\u0431\u0435\u043B \u2014 \u0443\u0434\u0430\u0440 \u043A\u043B\u0438\u043D\u043A\u043E\u043C");
    controlsText.setCharacterSize(16);
    controlsText.setFillColor(sf::Color(211, 214, 191));
    setCentered(controlsText, 600.f, 590.f);
    doorHintText.setString(L"E \u2014 \u0434\u0432\u0435\u0440\u0438 \u00B7 Esc \u2014 \u043F\u0440\u0438\u0432\u0430\u043B");
    doorHintText.setCharacterSize(16);
    doorHintText.setFillColor(sf::Color(211, 214, 191));
    setCentered(doorHintText, 600.f, 620.f);
    playLabel.setString(L"\u0412\u041E\u0419\u0422\u0418 \u0412 \u0421\u041A\u041B\u0415\u041F");
    aboutLabel.setString(L"\u041E \u041D\u0410\u0421");
    quitLabel.setString(L"\u041F\u041E\u041A\u0418\u041D\u0423\u0422\u042C \u0421\u041A\u041B\u0415\u041F");
    backLabel.setString(L"\u0412\u0415\u0420\u041D\u0423\u0422\u042C\u0421\u042F");
    for (sf::Text* text : { &playLabel, &aboutLabel, &quitLabel, &backLabel }) {
        text->setFont(headingFont);
        text->setLetterSpacing(1.08f);
        text->setCharacterSize(21);
        text->setFillColor(sf::Color(245, 226, 184));
        text->setOutlineColor(sf::Color(19, 17, 14));
        text->setOutlineThickness(1.5f);
    }
    setCentered(playLabel, 600.f, 374.f);
    setCentered(aboutLabel, 600.f, 452.f);
    setCentered(quitLabel, 600.f, 530.f);
    setCentered(backLabel, 600.f, 600.f);
    sf::Text pauseText(font);
    pauseText.setString(L"\u0422\u0418\u0428\u0418\u041D\u0410 \u041F\u0415\u0420\u0415\u0414 \u0411\u041E\u0415\u041C");
    styleHeading(pauseText, 27, sf::Color(240, 214, 168));
    setCentered(pauseText, 600.f, 358.f);
    sf::Text pauseHint(font);
    pauseHint.setString(L"Esc / P \u2014 \u043F\u0440\u043E\u0434\u043E\u043B\u0436\u0438\u0442\u044C \u043F\u0443\u0442\u044C");
    pauseHint.setCharacterSize(22);
    pauseHint.setFillColor(sf::Color(229, 215, 187));
    setCentered(pauseHint, 600.f, 437.f);
    sf::Text settingsTitle(font);
    settingsTitle.setString(L"\u0417\u0412\u0423\u041A\u0418 \u0418 \u0423\u041F\u0420\u0410\u0412\u041B\u0415\u041D\u0418\u0415");
    styleHeading(settingsTitle, 22, sf::Color(240, 214, 168));
    setCentered(settingsTitle, 600.f, 230.f);
    sf::Text settingsText(font);
    settingsText.setString(L"WASD \u2014 \u0434\u0432\u0438\u0436\u0435\u043D\u0438\u0435\n\u041F\u0440\u043E\u0431\u0435\u043B \u2014 \u0443\u0434\u0430\u0440 \u043A\u043B\u0438\u043D\u043A\u043E\u043C\nE \u2014 \u0434\u0432\u0435\u0440\u044C \u0438\u043B\u0438 \u0432\u044B\u0445\u043E\u0434\nEsc / P \u2014 \u043F\u0440\u0438\u0432\u0430\u043B");
    settingsText.setCharacterSize(20);
    settingsText.setLineSpacing(1.15f);
    settingsText.setFillColor(sf::Color(223, 222, 202));
    setCentered(settingsText, 600.f, 358.f);
    sf::Text musicLabel(font), effectsLabel(font), musicValue(font), effectsValue(font);
    musicLabel.setString(L"\u041C\u0423\u0417\u042B\u041A\u0410");
    effectsLabel.setString(L"\u0417\u0412\u0423\u041A\u0418 \u041C\u0418\u0420\u0410");
    for (sf::Text* label : { &musicLabel, &effectsLabel, &musicValue, &effectsValue }) {
        label->setCharacterSize(19);
        label->setFillColor(sf::Color(233, 215, 176));
    }
    setCentered(musicLabel, 490.f, 480.f);
    setCentered(effectsLabel, 490.f, 525.f);
    std::array<sf::RectangleShape, 4> volumeButtons;
    for (std::size_t i = 0; i < volumeButtons.size(); ++i) {
        auto& button = volumeButtons[i];
        button.setSize({ 36.f, 34.f });
        button.setPosition({ i % 2 == 0 ? 675.f : 755.f,
                             i < 2 ? 462.f : 507.f });
        button.setFillColor(sf::Color(49, 55, 45));
        button.setOutlineColor(sf::Color(151, 115, 69));
        button.setOutlineThickness(1.f);
    }
    sf::Text minusLabel(font), plusLabel(font);
    minusLabel.setString("-");
    plusLabel.setString("+");
    minusLabel.setCharacterSize(26);
    plusLabel.setCharacterSize(26);
    minusLabel.setFillColor(sf::Color::White);
    plusLabel.setFillColor(sf::Color::White);
    auto changeVolumeAt = [&](sf::Vector2f click) {
        for (std::size_t i = 0; i < volumeButtons.size(); ++i) {
            if (!volumeButtons[i].getGlobalBounds().contains(click)) continue;
            const float change = i % 2 == 0 ? -10.f : 10.f;
            if (i < 2) audio.changeMusicVolume(change);
            else audio.changeEffectsVolume(change);
            audio.play(SoundCue::Confirm, 0.6f);
            return true;
        }
        return false;
    };

    for (auto* text : {&menuTitle, &menuSubtitle, &controlsText, &doorHintText,
                       &settingsTitle, &settingsText}) {
        fitText(*text, 430.f);
        text->setOrigin(text->getLocalBounds().getCenter());
    }
    for (auto* text : {&gameOver, &levelDone, &catacombsDone, &bossDone,
                       &pauseText, &pauseHint, &resultHint}) {
        fitText(*text, 470.f);
        text->setOrigin(text->getLocalBounds().getCenter());
    }
    // Основной цикл: события, обновление игры, затем отрисовка.
    sf::Clock deltaClock;
    auto levelComplete = [&] {
        return stage == 3 ? !enemies.empty() && !enemies.front().alive && bossEncounter.deathTime >= 0.72f :
            stage == 2 ? escaped : secondWave &&
            std::all_of(enemies.begin(), enemies.end(),
            [](const Enemy& enemy) { return !enemy.alive; });
    };
    while (window.isOpen()) {
        // Ввод: окно, меню, покупки, переходы и повтор главы.
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            if (event->is<sf::Event::Resized>())
                updateView(window, gameView);
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::E && !doorKeyHeld) {
                    doorKeyHeld = true;
                    if (!mainMenuOpen && !paused && playerHP > 0 &&
                        !levelComplete()) {
                        if (stage == 2 && exitUnlocked &&
                            lengthOf(player.getPosition() - cellPosition(16, 10)) < 75.f) {
                            escaped = true;
                            coins += 15;
                            audio.play(SoundCue::Confirm);
                        }
                        const DoorAction action =
                            level.toggleNearbyDoor(spriteCenter(player));
                        if (action == DoorAction::Opening)
                            audio.play(SoundCue::DoorOpen, 0.65f);
                        else if (action == DoorAction::Closing)
                            audio.play(SoundCue::DoorClose);
                    }
                }
                if (mainMenuOpen && aboutOpen &&
                    (key->code == sf::Keyboard::Key::Escape ||
                     key->code == sf::Keyboard::Key::Enter)) {
                    aboutOpen = false;
                    audio.play(SoundCue::DoorClose);
                } else if (mainMenuOpen && settingsOpen &&
                    key->code == sf::Keyboard::Key::Escape) {
                    settingsOpen = false;
                    audio.play(SoundCue::DoorClose);
                } else if (mainMenuOpen && !settingsOpen && !aboutOpen &&
                           key->code == sf::Keyboard::Key::Enter) {
                    stage = 1;
                    restart();
                    mainMenuOpen = false;
                    settingsOpen = false;
                    audio.play(SoundCue::Confirm);
                    deltaClock.restart();
                } else if (mainMenuOpen && key->code == sf::Keyboard::Key::Escape) {
                    window.close();
                } else if (!mainMenuOpen && playerHP > 0 && !levelComplete() &&
                           (key->code == sf::Keyboard::Key::Escape ||
                            key->code == sf::Keyboard::Key::P)) {
                    if (paused && settingsOpen) settingsOpen = false;
                    else paused = !paused;
                    audio.play(SoundCue::DoorClose, 0.5f);
                    deltaClock.restart();
                } else if (!mainMenuOpen && stage < 3 && playerHP > 0 && levelComplete() &&
                           (key->code == sf::Keyboard::Key::Num1 ||
                            key->code == sf::Keyboard::Key::Num2)) {
                    const bool bought = progress.buy(key->code == sf::Keyboard::Key::Num2, coins, playerHP);
                    shopMessage = bought ? L"\u0423\u043B\u0443\u0447\u0448\u0435\u043D\u0438\u0435 \u043F\u0440\u0438\u043E\u0431\u0440\u0435\u0442\u0435\u043D\u043E" : L"\u041D\u0435\u0434\u043E\u0441\u0442\u0430\u0442\u043E\u0447\u043D\u043E \u043C\u043E\u043D\u0435\u0442 \u0438\u043B\u0438 \u0434\u043E\u0441\u0442\u0438\u0433\u043D\u0443\u0442 \u043C\u0430\u043A\u0441\u0438\u043C\u0443\u043C";
                    if (bought) audio.play(SoundCue::Confirm);
                } else if (!mainMenuOpen &&
                           stage < 3 && playerHP > 0 && levelComplete() &&
                           key->code == sf::Keyboard::Key::Enter) {
                    const int carriedCoins = coins;
                    const int carriedHP = playerHP;
                    ++stage;
                    stageStartCoins = carriedCoins;
                    stageStartProgress = progress;
                    restart();
                    coins = carriedCoins;
                    playerHP = std::min(progress.maxHP(), carriedHP + 25);
                    deltaClock.restart();
                } else if (!mainMenuOpen && (playerHP <= 0 || levelComplete()) &&
                           key->code == sf::Keyboard::Key::Escape) {
                    mainMenuOpen = true;
                    paused = settingsOpen = aboutOpen = false;
                } else if (!mainMenuOpen &&
                           (playerHP <= 0 || levelComplete()) &&
                           key->code == sf::Keyboard::Key::R) {
                    if (stage == 3 && playerHP > 0) stage = 1;
                    restart();
                    deltaClock.restart();
                }
            }
            if (const auto* key = event->getIf<sf::Event::KeyReleased>()) {
                if (key->code == sf::Keyboard::Key::E) doorKeyHeld = false;
            }
            if (mainMenuOpen) {
                if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mouse->button != sf::Mouse::Button::Left) continue;
                    sf::Vector2f click = window.mapPixelToCoords(mouse->position);
                    if (aboutOpen) {
                        if (aboutScreen.backButton().getGlobalBounds().contains(click)) {
                            aboutOpen = false;
                            audio.play(SoundCue::DoorClose);
                        }
                    } else if (settingsOpen) {
                        if (!changeVolumeAt(click) &&
                            (backButton.getGlobalBounds().contains(click) ||
                             settingsIcon.getGlobalBounds().contains(click))) {
                            settingsOpen = false;
                            audio.play(SoundCue::DoorClose);
                        }
                    } else if (playButton.getGlobalBounds().contains(click)) {
                        stage = 1;
                        restart();
                        mainMenuOpen = false;
                        settingsOpen = false;
                        audio.play(SoundCue::Confirm);
                        deltaClock.restart();
                    } else if (aboutButton.getGlobalBounds().contains(click)) {
                        aboutOpen = true;
                        audio.play(SoundCue::Confirm);
                    } else if (quitButton.getGlobalBounds().contains(click)) {
                        window.close();
                    } else if (settingsIcon.getGlobalBounds().contains(click)) {
                        settingsOpen = !settingsOpen;
                        audio.play(SoundCue::Confirm);
                    }
                }
            } else if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouse->button == sf::Mouse::Button::Left) {
                    const sf::Vector2f click =
                        window.mapPixelToCoords(mouse->position);
                    if (paused && settingsOpen) {
                        if (!changeVolumeAt(click) &&
                            (backButton.getGlobalBounds().contains(click) ||
                             settingsIcon.getGlobalBounds().contains(click))) {
                            settingsOpen = false;
                            audio.play(SoundCue::DoorClose);
                        }
                    } else if (paused &&
                               settingsIcon.getGlobalBounds().contains(click)) {
                        settingsOpen = true;
                        audio.play(SoundCue::Confirm);
                    } else if (playerHP > 0 && !levelComplete() &&
                               pauseIcon.getGlobalBounds().contains(click)) {
                        paused = !paused;
                        audio.play(SoundCue::DoorClose, 0.5f);
                        deltaClock.restart();
                    }
                }
            }
        }
        if (!window.isOpen()) break;

        // Время кадра и обновление состояния финальной заставки.
        float dt = std::min(deltaClock.restart().asSeconds(), 0.05f);
        if (!mainMenuOpen && stage == 3 && playerHP > 0 && levelComplete()) endingTime += dt;
        bool playerMoving = false;
        if (!mainMenuOpen && !paused && playerHP > 0 && !levelComplete()) {
            lootAnimationTime += dt;
            playerAttackCooldown += dt;
            const bool completedBeforeUpdate = levelComplete();
            if (waveNoticeTime > 0.f)
                waveNoticeTime = std::max(0.f, waveNoticeTime - dt);

            if (playerHP > 0) {
                sf::Vector2f movement{ 0.f, 0.f };
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
                    movement.y -= 1.f; heroAnim.direction = 1;
                } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
                    movement.y += 1.f; heroAnim.direction = 0;
                }
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
                    movement.x -= 1.f; heroAnim.direction = 2;
                } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
                    movement.x += 1.f; heroAnim.direction = 3;
                }
                float size = lengthOf(movement);
                const float speed = level.inWater(player.getPosition()) ?
                    134.f : 180.f;
                if (size > 0.f)
                    playerMoving = moveActor(player,
                        { movement.x / size * speed * dt,
                          movement.y / size * speed * dt }, level);
                if (playerMoving) {
                    footstepClock += dt;
                    if (footstepClock >= 0.27f) {
                        footstepClock = 0.f;
                        audio.play(static_cast<SoundCue>(
                            static_cast<std::size_t>(SoundCue::Step1) +
                            footstepIndex % 3), 0.4f);
                        ++footstepIndex;
                    }
                } else {
                    footstepClock = 0.f;
                }

                loot.erase(std::remove_if(loot.begin(), loot.end(),
                    [&](const Loot& item) {
                        if (lengthOf(item.position - spriteCenter(player)) >= 34.f)
                            return false;
                        if (item.kind == Loot::Kind::Potion) {
                            if (playerHP >= progress.maxHP()) return false;
                            playerHP = std::min(progress.maxHP(), playerHP + 20);
                            audio.play(SoundCue::Potion, 0.75f);
                        } else {
                            ++coins;
                            audio.play(SoundCue::Coin, 0.7f);
                        }
                        return true;
                    }), loot.end());
            }

        // Ближняя атака героя и разрушение предметов.
            if (playerHP > 0 &&
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) &&
                playerAttackCooldown >= 0.5f) {
                playerAttackCooldown = 0.f;
                heroAnim.start(Animation::Action::Attack); // только замах
                slashPlaying = true;
                slashTime = 0.f;
                slashDirection = heroAnim.direction;
                audio.play(SoundCue::Swing, 0.8f);
                if (level.attackProps(spriteCenter(player), heroAnim.direction))
                    audio.play(SoundCue::EnemyHit, 0.55f);
                damageEnemies(player, heroAnim.direction,
                              enemies, impacts, combatEvents, progress.bonusDamage());
            }

        // Волны противников и условия открытия выхода.
            if (stage == 1 && playerHP > 0 && !secondWave &&
                startSecondWave(enemies, player)) {
                secondWave = true;
                waveNoticeTime = 3.f;
                audio.play(SoundCue::Wave, 0.55f);
            }
            if (stage == 2 && playerHP > 0 && !exitUnlocked) {
                const bool cleared = std::none_of(enemies.begin(), enemies.end(),
                    [](const Enemy& e) { return e.active && e.alive; });
                if (cleared) {
                    waveDelay += dt;
                    projectiles.clear();
                    if (waveDelay >= 2.f) {
                        waveDelay = 0.f;
                        coins += 5;
                        playerHP = std::min(progress.maxHP(), playerHP + 20);
                        if (catacombWave < 3) {
                            ++catacombWave;
                            const int first = catacombWave == 2 ? 2 : 5;
                            const int last = catacombWave == 2 ? 5 : 7;
                            for (int i = first; i < last; ++i) {
                                Enemy& e = enemies[i];
                                // Выбираем свободную точку появления вдали от героя.
                                if (lengthOf(e.spawn - player.getPosition()) < 190.f) {
                                    for (auto cell : {sf::Vector2i{2,9}, {10,2}, {16,9}, {3,2}}) {
                                        const auto pos = cellPosition(cell.x, cell.y);
                                        bool occupied = false;
                                        for (const auto& other : enemies)
                                            if (other.active && other.alive &&
                                                lengthOf(other.sprite.getPosition() - pos) < 64.f)
                                                occupied = true;
                                        if (!occupied && level.canStand(pos) &&
                                            lengthOf(pos - player.getPosition()) >= 190.f) {
                                            e.sprite.setPosition(pos);
                                            e.mind.home = pos;
                                            break;
                                        }
                                    }
                                }
                                e.active = true;
                            }
                            waveNoticeTime = 3.f;
                            audio.play(SoundCue::Wave, 0.55f);
                        } else {
                            exitUnlocked = true;
                            audio.play(SoundCue::Confirm);
                        }
                    }
                }
            }
            if (stage == 3) {
                if (!bossEncounter.announced) {
                    bossEncounter.announced = true;
                    audio.play(SoundCue::Wave, 0.7f);
                    waveNoticeTime = 2.5f;
                }
                bossEncounter.update(enemies.front(), player, heroAnim, playerHP,
                                     level, dt, combatEvents, projectiles);
            }
            updateEnemies(enemies, player, heroAnim, playerHP,
                          level, dt, combatEvents, projectiles,
                          stage == 3 ? &bossEncounter.playerGrace : nullptr);
            if (stage == 3 && !enemies.front().alive && !bossEncounter.rewarded) {
                bossEncounter.rewarded = true;
                coins += 40;
            }
        // Озвучиваем накопленные события боя.
            for (CombatEvent event : combatEvents) {
                if (event == CombatEvent::EnemyHit)
                    audio.play(SoundCue::EnemyHit);
                else if (event == CombatEvent::EnemyDied)
                    audio.play(SoundCue::EnemyFall, 0.75f);
                else if (event == CombatEvent::PlayerHit)
                    audio.play(SoundCue::PlayerHit);
            }
            combatEvents.clear();
            if (!completedBeforeUpdate && levelComplete())
                audio.play(SoundCue::Confirm, 0.8f);

            std::vector<sf::Vector2f> actorPositions{ player.getPosition() };
            for (const Enemy& enemy : enemies)
                if (enemy.active && enemy.alive)
                    actorPositions.push_back(enemy.sprite.getPosition());
            level.update(dt, random, loot, actorPositions);

            heroAnim.update(dt, playerMoving);
            heroAnim.apply(player);
            player.setColor(heroAnim.action == Animation::Action::Hurt ?
                sf::Color(255, 145, 145) : sf::Color::White);

            if (slashPlaying) {
                slashTime += dt;
                if (slashTime >= 0.4f) slashPlaying = false;
            }
            for (Impact& hit : impacts) hit.time += dt;
            impacts.erase(std::remove_if(impacts.begin(), impacts.end(),
                [](const Impact& hit) { return hit.time >= 0.4f; }),
                impacts.end());
        }
        audio.setMusicPlaying(!mainMenuOpen && !paused && playerHP > 0 &&
                              !levelComplete());
        audio.update();

        window.clear(sf::Color(9, 13, 20));
        const sf::Vector2f cursor =
            window.mapPixelToCoords(sf::Mouse::getPosition(window));
        auto drawButton = [&](const sf::RectangleShape& button) {
            const bool hovered = button.getGlobalBounds().contains(cursor);
            const sf::Texture& texture = hovered ? buttonHoverTexture :
                                                   buttonNormalTexture;
            menuButton.setTexture(texture, true);
            menuButton.setPosition(button.getPosition());
            menuButton.setScale({ button.getSize().x / texture.getSize().x,
                                  button.getSize().y / texture.getSize().y });
            window.draw(menuButton);
        };
        auto drawAudioSettings = [&] {
            window.draw(settingsTitle);
            window.draw(settingsText);
            window.draw(musicLabel);
            window.draw(effectsLabel);
            musicValue.setString(std::to_string(audio.musicVolume()));
            effectsValue.setString(std::to_string(audio.effectsVolume()));
            setCentered(musicValue, 733.f, 480.f);
            setCentered(effectsValue, 733.f, 525.f);
            window.draw(musicValue);
            window.draw(effectsValue);
            for (std::size_t i = 0; i < volumeButtons.size(); ++i) {
                window.draw(volumeButtons[i]);
                sf::Text& symbol = i % 2 == 0 ? minusLabel : plusLabel;
                setCentered(symbol, volumeButtons[i].getPosition().x + 18.f,
                            volumeButtons[i].getPosition().y + 16.f);
                window.draw(symbol);
            }
            drawButton(backButton);
            window.draw(backLabel);
        };
        if (mainMenuOpen) {
            window.draw(menuBackground);
            window.draw(menuDim);
            if (aboutOpen) {
                aboutScreen.draw(window);
                drawButton(aboutScreen.backButton());
                window.draw(aboutScreen.backLabel());
            } else if (settingsOpen) {
                window.draw(menuFrame);
                drawAudioSettings();
            } else {
                window.draw(menuFrame);
                window.draw(chapterText);
                window.draw(menuTitle);
                window.draw(menuSubtitle);
                window.draw(controlsText);
                window.draw(doorHintText);
                drawButton(playButton);
                drawButton(aboutButton);
                drawButton(quitButton);
                window.draw(playLabel);
                window.draw(aboutLabel);
                window.draw(quitLabel);
            }
            if (!aboutOpen) window.draw(settingsIcon);
        } else {
            level.draw(window,
                stage >= 2 ? catacombFloor : floor,
                stage >= 2 ? catacombWall : wall,
                stage >= 2 ? catacombProp : prop,
                barrel, crate, stone, door);
            for (const Loot& item : loot) {
                const int frame = static_cast<int>(
                    lootAnimationTime / 0.12f) % 5;
                sf::Sprite& lootSprite = item.kind == Loot::Kind::Coin ?
                    coin : potion;
                lootSprite.setTextureRect(sf::IntRect(
                    { frame * CELL, 0 }, { CELL, CELL }));
                lootSprite.setPosition(item.position);
                window.draw(lootSprite);
            }
            if (stage == 3) bossEncounter.draw(window, combatFXTexture);
            drawEnemies(window, enemies, enemyBar, enemyFill, enemyText, combatFXTexture);
            drawProjectiles(window, projectiles, combatFXTexture);
            if (stage == 3 && !enemies.front().alive && bossEncounter.deathTime < 0.72f)
                window.draw(enemies.front().sprite);
            if (stage == 2 && exitUnlocked) {
                sf::CircleShape exitRing(24.f);
                exitRing.setPosition(cellPosition(16, 10) + sf::Vector2f{8.f, 8.f});
                exitRing.setFillColor(sf::Color(35, 110, 130, 100));
                exitRing.setOutlineThickness(3.f);
                exitRing.setOutlineColor(sf::Color(140, 220, 210));
                window.draw(exitRing);
            }
            window.draw(player);

            if (effectsLoaded && slashPlaying) {
                int frame = std::min(static_cast<int>(slashTime / 0.1f), 3);
                slash.setTextureRect(sf::IntRect(
                    { frame * CELL, 0 }, { CELL, CELL }));
                sf::Vector2f position = spriteCenter(player);
                switch (slashDirection) {
                    case 1:
                        position.y -= 50.f;
                        slash.setRotation(sf::degrees(-90.f));
                        break;
                    case 2:
                        position.x -= 50.f;
                        slash.setRotation(sf::degrees(180.f));
                        break;
                    case 3:
                        position.x += 50.f;
                        slash.setRotation(sf::degrees(0.f));
                        break;
                    default:
                        position.y += 50.f;
                        slash.setRotation(sf::degrees(90.f));
                }
                slash.setPosition(position);
                window.draw(slash);
            }
            if (effectsLoaded) {
                for (const Impact& hit : impacts) {
                    int frame = std::min(static_cast<int>(hit.time / 0.1f), 3);
                    impactSprite.setTextureRect(sf::IntRect(
                        { frame * CELL, CELL }, { CELL, CELL }));
                    impactSprite.setPosition(hit.position);
                    window.draw(impactSprite);
                }
            }
            window.draw(hud);
            drawHealthBar(window, playerBar, playerFill, { 36.f, 34.f },
                          { 59.f, 27.f }, 175, 17, 68,
                          playerHP, progress.maxHP());
            playerText.setString(std::to_string(playerHP) + "/" +
                                 std::to_string(progress.maxHP()));
            setCentered(playerText, 182.f, 70.f);
            window.draw(playerText);
            window.draw(hudCoin);
            coinsText.setString(std::to_string(coins));
            window.draw(coinsText);
            if (stage == 3 && !levelComplete() && playerHP > 0 && !paused) {
                sf::RectangleShape track({480.f, 14.f});
                track.setPosition({360.f, 100.f});
                track.setFillColor(sf::Color(29, 20, 31, 240));
                track.setOutlineColor(sf::Color(155, 123, 83));
                track.setOutlineThickness(1.f);
                window.draw(track);
                sf::RectangleShape fill({480.f * enemies.front().hp / enemies.front().maxHP, 14.f});
                fill.setPosition({360.f, 100.f});
                fill.setFillColor(sf::Color(141, 65, 87));
                window.draw(fill);
                window.draw(bossName);
                bossHealth.setString(std::to_string(enemies.front().hp) + " / 300");
                setCentered(bossHealth, 600.f, 107.f);
                window.draw(bossHealth);
                bossPhase.setString(enemies.front().hp <= 150 ?
                    L"\u042F\u0440\u043E\u0441\u0442\u044C \u0434\u0443\u0448 \u00B7 \u043F\u043E\u043A\u0438\u043D\u044C \u043E\u0442\u043C\u0435\u0447\u0435\u043D\u043D\u044B\u0435 \u043A\u0440\u0443\u0433\u0438" :
                    L"\u0421\u0431\u043E\u0440 \u0434\u0443\u0448 \u00B7 \u0430\u0442\u0430\u043A\u0443\u0439 \u043F\u043E\u0441\u043B\u0435 \u0437\u0430\u043A\u043B\u0438\u043D\u0430\u043D\u0438\u044F");
                setCentered(bossPhase, 600.f, 763.f);
                window.draw(bossPhase);
            }
            // Результат главы: смерть, привал с улучшениями либо финал игры.
            if (playerHP <= 0 || levelComplete()) {
                if (playerHP > 0 && stage < 3) {
                    drawUpgradeScreen(window, font, headingFont, progress, coins, playerHP, stage, shopMessage);
                } else if (playerHP > 0) {
                    window.draw(menuBackground);
                    drawEnding(window, font, headingFont, coins, endingTime);
                } else {
                    window.draw(menuDim);
                    window.draw(resultPanel);
                    window.draw(gameOver);
                    window.draw(resultHint);
                }
            } else if (paused) {
                window.draw(menuDim);
                if (settingsOpen) {
                    window.draw(menuFrame);
                    drawAudioSettings();
                } else {
                    window.draw(resultPanel);
                    window.draw(pauseText);
                    window.draw(pauseHint);
                }
                window.draw(settingsIcon);
            } else {
                stageBadge.setString(stage == 3 ? L"III \u00B7 \u0417\u0410\u041B \u041F\u0415\u0427\u0410\u0422\u0415\u0419" :
                    stage == 1 ? L"I \u00B7 \u041C\u0428\u0418\u0421\u0422\u042B\u0419 \u0421\u041A\u041B\u0415\u041F" :
                    exitUnlocked ? L"\u041F\u0435\u0447\u0430\u0442\u044C \u0441\u043D\u044F\u0442\u0430 \u00B7 \u0432\u044B\u0445\u043E\u0434 \u0441\u043F\u0440\u0430\u0432\u0430 \u0432\u043D\u0438\u0437\u0443 [E]" :
                    std::wstring(L"II \u00B7 \u041A\u0410\u0422\u0410\u041A\u041E\u041C\u0411\u042B \u00B7 \u043D\u0430\u0442\u0438\u0441\u043A ") + std::to_wstring(catacombWave) + L" / 3");
                setCentered(stageBadge, 710.f, 35.f);
                window.draw(stageBadge);
                if (waveNoticeTime > 0.f) {
                    window.draw(wavePanel);
                    waveNotice.setString(stage == 3 ? L"\u041F\u041E\u0416\u0418\u0420\u0410\u0422\u0415\u041B\u042C \u0414\u0423\u0428 \u041F\u0420\u041E\u0411\u0423\u0416\u0414\u0401\u041D" :
                        stage == 2 && catacombWave == 3 ? L"\u0421\u0422\u0420\u0410\u0416 \u041F\u0415\u0427\u0410\u0422\u0418 \u0418\u0414\u0401\u0422 \u0417\u0410 \u0422\u041E\u0411\u041E\u0419" :
                        L"\u0418\u0417 \u0422\u042C\u041C\u042B \u0418\u0414\u0423\u0422 \u041D\u041E\u0412\u042B\u0415 \u0421\u0422\u0420\u0410\u0416\u0418");
                    fitText(waveNotice, 440.f);
                    setCentered(waveNotice, 600.f, 152.f);
                    window.draw(waveNotice);
                }
                window.draw(pauseIcon);
            }
        }
        window.display();
    }
    return 0;
}
