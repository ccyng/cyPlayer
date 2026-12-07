/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

#include "Rect.h"
#include "Render/Renderer.h"

#include <cstddef>
#include <map>
#include <string>

namespace mp
{
    class Atlas
    {
    public:
        void load(const unsigned char* png, size_t pngSize, const unsigned char* json, size_t jsonSize);

        const std::map<std::string, Rect>& getFrames() const { return frames; }
        const Render::GLTexture& getTexture() const { return texture; }
        Rect getUV(const std::string& name) const;

        void draw(Render::Renderer& renderer, const Rect& frame, float x, float y, float w, float h) const;
        void draw(Render::Renderer& renderer, const std::string& name, float x, float y, float scale = 1.0f) const;

    private:
        Render::GLTexture texture;
        std::map<std::string, Rect> frames;
    };
}
