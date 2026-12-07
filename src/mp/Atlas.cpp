/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#include "Atlas.h"
#include "Texture.h"

#include <regex>

namespace mp
{
    void Atlas::load(const unsigned char* png, size_t pngSize, const unsigned char* json, size_t jsonSize)
    {
        loadTexture(texture, png, pngSize);

        std::string text;
        for (size_t i = 0; i < jsonSize; ++i)
        {
            if (json[i] > 0 && json[i] < 128)
            {
                text += static_cast<char>(json[i]);
            }
        }

        std::regex pattern(R"re("([^"]+)"\s*:\s*\{\s*"frame"\s*:\s*\{\s*"x"\s*:\s*(\d+)\s*,\s*"y"\s*:\s*(\d+)\s*,\s*"w"\s*:\s*(\d+)\s*,\s*"h"\s*:\s*(\d+))re");
        for (auto it = std::sregex_iterator(text.begin(), text.end(), pattern); it != std::sregex_iterator(); ++it)
        {
            const std::smatch& m = *it;
            frames[m[1].str()] = Rect{ std::stof(m[2].str()), std::stof(m[3].str()), std::stof(m[4].str()), std::stof(m[5].str()) };
        }
    }

    Rect Atlas::getUV(const std::string& name) const
    {
        auto it = frames.find(name);
        if (it == frames.end())
        {
            return Rect{};
        }

        float width = static_cast<float>(texture.GetWidth());
        float height = static_cast<float>(texture.GetHeight());
        return Rect{ it->second.x / width, it->second.y / height, it->second.w / width, it->second.h / height };
    }

    void Atlas::draw(Render::Renderer& renderer, const Rect& frame, float x, float y, float w, float h) const
    {
        float width = static_cast<float>(texture.GetWidth());
        float height = static_cast<float>(texture.GetHeight());
        renderer.DrawQuad(x, y, w, h, texture, frame.x / width, frame.y / height, (frame.x + frame.w) / width, (frame.y + frame.h) / height);
    }

    void Atlas::draw(Render::Renderer& renderer, const std::string& name, float x, float y, float scale) const
    {
        auto it = frames.find(name);
        if (it != frames.end())
        {
            draw(renderer, it->second, x, y, it->second.w * scale, it->second.h * scale);
        }
    }
}
