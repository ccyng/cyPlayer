/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

#include "Atlas.h"

#include <map>
#include <string>

namespace mp
{
    class Alphabet
    {
    public:
        void load(const unsigned char* png, size_t pngSize, const unsigned char* json, size_t jsonSize);

        float width(const std::string& text, float scale) const;
        void draw(Render::Renderer& renderer, const std::string& text, float x, float baseline, float scaleX, float scaleY, float clipLeft = -1.0e9f, float clipRight = 1.0e9f) const;
        void drawScrolling(Render::Renderer& renderer, const std::string& text, float x, float baseline, float maxWidth, float time, float scale = 1.0f) const;

    private:
        Atlas atlas;
        std::map<char, Rect> glyphs;
    };
}
