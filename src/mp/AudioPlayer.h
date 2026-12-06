/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

#include "Base/Audio.h"

#include <miniaudio.h>

#include <filesystem>

namespace mp
{
    class AudioPlayer
    {
    public:
        AudioPlayer();
        ~AudioPlayer();

        AudioPlayer(const AudioPlayer&) = delete;
        AudioPlayer& operator=(const AudioPlayer&) = delete;

        bool load(const std::filesystem::path& path);
        void unload();

        void play();
        void pause();
        void restart();
        void seek(float fraction);
        void setVolume(float volume);

        bool isLoaded() const { return sound != nullptr; }
        bool atEnd() const;
        float getPosition() const;
        float getLength() const;

    private:
        Base::AudioEngine engine;
        ma_sound* sound = nullptr;
        ma_audio_buffer* buffer = nullptr;
    };
}
