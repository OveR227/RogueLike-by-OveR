#pragma once

#include <SFML/Audio.hpp>
#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <list>

// Visual Studio: подключаем SFML Audio той же конфигурации, что и остальные модули.
// Добавьте SFML/lib в дополнительные каталоги библиотек проекта.
#if defined(_MSC_VER) && !defined(SFML_STATIC)
#ifdef _DEBUG
#pragma comment(lib, "sfml-audio-d.lib")
#else
#pragma comment(lib, "sfml-audio.lib")
#endif
#endif

// Все звуковые файлы расположены в assets/sounds.
enum class SoundCue : std::size_t {
    Swing, EnemyHit, PlayerHit, EnemyFall,
    Step1, Step2, Step3, Coin, Potion,
    DoorOpen, DoorClose, Confirm, Wave,
    Count
};

class GameAudio {
    static constexpr std::size_t count = static_cast<std::size_t>(SoundCue::Count);
    std::array<sf::SoundBuffer, count> buffers_{};
    std::array<bool, count> available_{};

    struct Voice {
        sf::Sound sound;
        float gain;
        Voice(const sf::SoundBuffer& buffer, float volumeGain)
            : sound(buffer), gain(volumeGain) {}
    };
    // Голоса и буферы звука существуют до завершения воспроизведения.
    std::list<Voice> voices_;
    sf::Music music_;
    bool hasMusic_ = false;
    bool musicPlaying_ = false;
    float musicVolume_ = 35.f;
    float effectsVolume_ = 65.f;

public:
    // Загружаем звуки и фоновую музыку.
    GameAudio() {
        constexpr std::array<const char*, count> paths{
            "assets/sounds/sword_swing.wav",
            "assets/sounds/sword_hit.wav",
            "assets/sounds/player_hit.wav",
            "assets/sounds/enemy_fall.wav",
            "assets/sounds/footstep_wet_stone_1.wav",
            "assets/sounds/footstep_wet_stone_2.wav",
            "assets/sounds/footstep_wet_stone_3.wav",
            "assets/sounds/coin_pickup.wav",
            "assets/sounds/item_pickup.wav",
            "assets/sounds/chest_open.wav",
            "assets/sounds/ui_back.wav",
            "assets/sounds/ui_confirm.wav",
            "assets/sounds/boss_arrives.wav"
        };
        for (std::size_t i = 0; i < count; ++i) {
            available_[i] = buffers_[i].loadFromFile(paths[i]);
            if (!available_[i]) std::cerr << "Cannot load " << paths[i] << '\n';
        }
        hasMusic_ = music_.openFromFile(
            "assets/sounds/calm_level_music_loop.wav");
        if (!hasMusic_)
            std::cerr << "Cannot load assets/sounds/calm_level_music_loop.wav\n";
        music_.setLooping(true);
        music_.setVolume(musicVolume_);
    }

    // Запускаем звуковой эффект с нужной громкостью.
    void play(SoundCue cue, float gain = 1.f) {
        const auto index = static_cast<std::size_t>(cue);
        if (!available_[index] || effectsVolume_ <= 0.f) return;
        update();
        if (voices_.size() >= 16) return;
        voices_.emplace_back(buffers_[index], gain);
        Voice& voice = voices_.back();
        voice.sound.setVolume(effectsVolume_ * voice.gain);
        voice.sound.play();
    }

    // Освобождаем завершившиеся звуковые голоса.
    void update() {
        voices_.remove_if([](const Voice& voice) {
            return voice.sound.getStatus() == sf::SoundSource::Status::Stopped;
        });
    }

    // Приостанавливаем или продолжаем музыку.
    void setMusicPlaying(bool shouldPlay) {
        if (!hasMusic_ || shouldPlay == musicPlaying_) return;
        if (shouldPlay) music_.play();
        else music_.pause();
        musicPlaying_ = shouldPlay;
    }

    // Начинаем музыку главы заново.
    void restartMusic() {
        if (hasMusic_) music_.stop();
        musicPlaying_ = false;
        voices_.clear();
    }

    // Меняем громкость музыки в допустимых пределах.
    void changeMusicVolume(float change) {
        musicVolume_ = std::clamp(musicVolume_ + change, 0.f, 100.f);
        music_.setVolume(musicVolume_);
    }

    // Меняем громкость эффектов в допустимых пределах.
    void changeEffectsVolume(float change) {
        effectsVolume_ = std::clamp(effectsVolume_ + change, 0.f, 100.f);
        for (Voice& voice : voices_)
            voice.sound.setVolume(effectsVolume_ * voice.gain);
    }

    int musicVolume() const { return static_cast<int>(musicVolume_); }
    int effectsVolume() const { return static_cast<int>(effectsVolume_); }
};
