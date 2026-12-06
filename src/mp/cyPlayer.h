/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

#include "Game.h"
#include "Alphabet.h"
#include "Atlas.h"
#include "AudioPlayer.h"
#include "Song.h"

#include <filesystem>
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
        void select(int index);
        void handleInput();

        void drawBackground(float deltaTime);
        void drawThumbnails();
        void drawThumbnail(Song& song, float cx, float cy, float alpha);
        void drawControl(const std::string& name, float x, float y, float scale = 1.0f);
        void drawControls();
        void drawSongInfo();

        AudioPlayer audio;
        Atlas ui;
        Alphabet alphabet;

        std::vector<Song> songs;
        int selected = 0;
        int loaded = -1;
        float scroll = 0.0f;
        float volume = 0.5f;
        bool playing = true;
        int dragging = 0;
        float backgroundTime = 0.0f;
        float marqueeTime = 0.0f;
    };
}
