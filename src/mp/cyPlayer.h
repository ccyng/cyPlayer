/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

#include "Game.h"
#include "Alphabet.h"
#include "Atlas.h"
#include "AudioPlayer.h"
#include "Discord.h"
#include "Song.h"

#include <filesystem>
#include <random>
#include <string>
#include <vector>

namespace mp
{
    class cyPlayer : public Base::Game
    {
    public:
        cyPlayer(const std::filesystem::path& directory);

        void update(float deltaTime) override;

    private:
        void openFolder(const std::filesystem::path& folder);
        void select(int index);
        void startFromView(int index);
        void playQueue(int position);
        void skip(int direction);
        void handleInput();
        void updatePresence();

        void drawBackground(float deltaTime);
        void drawThumbnails();
        void drawTilted(const Render::GLTexture* texture, const Rect& uv, float cx, float cy, float w, float h, const Render::Color& color);
        void drawControl(const std::string& name, float x, float y, float scale = 1.0f);
        void drawControls();
        void drawSongInfo();

        AudioPlayer audio;
        Atlas ui;
        Alphabet alphabet;
        Discord discord;
        std::mt19937 random{ std::random_device{}() };

        std::filesystem::path songsRoot;
        std::filesystem::path currentFolder;
        std::vector<Song> entries;
        int selected = 0;
        float scroll = 0.0f;

        std::vector<Track> queue;
        int queuePosition = -1;
        std::filesystem::path playingPath;

        float volume = 0.5f;
        bool playing = true;
        bool looping = false;
        bool shuffling = false;
        int dragging = 0;
        float backgroundTime = 0.0f;
        float marqueeTime = 0.0f;

        std::filesystem::path presencePath;
        bool presencePlaying = false;
        double presenceStart = 0.0;
    };
}
