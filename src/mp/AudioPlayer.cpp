/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#include "AudioPlayer.h"
#include "Utils/StringTools.h"

#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

#include <cstdlib>
#include <string>

namespace mp
{
    AudioPlayer::AudioPlayer()
    {
        engine.Init();
    }

    AudioPlayer::~AudioPlayer()
    {
        unload();
    }

    bool AudioPlayer::load(const std::filesystem::path& path)
    {
        unload();

        std::string file = path.string();

        if (Utils::StringTools::EndsWith(Utils::StringTools::ToLower(file), ".ogg"))
        {
            int channels = 0;
            int sampleRate = 0;
            short* pcm = nullptr;
            int frames = stb_vorbis_decode_filename(file.c_str(), &channels, &sampleRate, &pcm);
            if (frames <= 0)
            {
                return false;
            }

            ma_audio_buffer_config config = ma_audio_buffer_config_init(ma_format_s16, static_cast<ma_uint32>(channels), static_cast<ma_uint64>(frames), pcm, nullptr);
            config.sampleRate = static_cast<ma_uint32>(sampleRate);

            buffer = new ma_audio_buffer{};
            ma_result result = ma_audio_buffer_init_copy(&config, buffer);
            std::free(pcm);

            if (result != MA_SUCCESS)
            {
                delete buffer;
                buffer = nullptr;
                return false;
            }

            sound = new ma_sound{};
            if (ma_sound_init_from_data_source(engine.GetHandle(), buffer, 0, nullptr, sound) != MA_SUCCESS)
            {
                delete sound;
                sound = nullptr;
                return false;
            }

            return true;
        }

        sound = new ma_sound{};
        if (ma_sound_init_from_file(engine.GetHandle(), file.c_str(), 0, nullptr, nullptr, sound) != MA_SUCCESS)
        {
            delete sound;
            sound = nullptr;
            return false;
        }

        return true;
    }

    void AudioPlayer::unload()
    {
        if (sound != nullptr)
        {
            ma_sound_uninit(sound);
            delete sound;
            sound = nullptr;
        }

        if (buffer != nullptr)
        {
            ma_audio_buffer_uninit(buffer);
            delete buffer;
            buffer = nullptr;
        }
    }

    void AudioPlayer::play()
    {
        if (sound != nullptr)
        {
            ma_sound_start(sound);
        }
    }

    void AudioPlayer::pause()
    {
        if (sound != nullptr)
        {
            ma_sound_stop(sound);
        }
    }

    void AudioPlayer::restart()
    {
        if (sound != nullptr)
        {
            ma_sound_seek_to_pcm_frame(sound, 0);
            ma_sound_start(sound);
        }
    }

    void AudioPlayer::seek(float fraction)
    {
        if (sound != nullptr)
        {
            ma_uint64 length = 0;
            ma_sound_get_length_in_pcm_frames(sound, &length);
            ma_sound_seek_to_pcm_frame(sound, static_cast<ma_uint64>(fraction * static_cast<float>(length)));
        }
    }

    void AudioPlayer::setVolume(float volume)
    {
        ma_engine_set_volume(engine.GetHandle(), volume);
    }

    bool AudioPlayer::atEnd() const
    {
        return sound != nullptr && ma_sound_at_end(sound);
    }

    float AudioPlayer::getPosition() const
    {
        float position = 0.0f;
        if (sound != nullptr)
        {
            ma_sound_get_cursor_in_seconds(sound, &position);
        }

        return position;
    }

    float AudioPlayer::getLength() const
    {
        float length = 0.0f;
        if (sound != nullptr)
        {
            ma_sound_get_length_in_seconds(sound, &length);
        }

        return length;
    }
}
