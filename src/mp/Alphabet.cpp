/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#include "Alphabet.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string_view>

namespace mp
{
    namespace
    {
        constexpr float kSpaceWidth = 18.0f;
        constexpr float kLetterGap = 3.0f;
        constexpr float kScrollPause = 3.0f;
        constexpr float kScrollSpeed = 80.0f;
        constexpr float kScrollGap = 100.0f;

        char glyphChar(const std::string& name)
        {
            static const std::map<std::string, char> symbols = {
                { "Exclamation", '!' }, { "LParentheses", '(' }, { "RParentheses", ')' }, { "QuestionMark", '?' },
                { "at", '@' }, { "colon", ':' }, { "dollarSign", '$' }, { "hashtag", '#' },
                { "minus", '-' }, { "period", '.' }, { "plus", '+' }
            };

            if (name.size() == 4 && (name.starts_with("cap") || name.starts_with("num")))
            {
                return name[3];
            }

            if (name.size() == 4 && name.starts_with("low"))
            {
                return static_cast<char>(std::tolower(static_cast<unsigned char>(name[3])));
            }

            auto it = symbols.find(name);
            return it != symbols.end() ? it->second : '\0';
        }

        float glyphDrop(char c, const Rect& glyph)
        {
            if (std::string_view("gjpqy").find(c) != std::string_view::npos)
            {
                return glyph.h * 0.35f;
            }

            if (std::string_view("()$@#").find(c) != std::string_view::npos)
            {
                return 10.0f;
            }

            return c == '-' ? -15.0f : 0.0f;
        }
    }

    void Alphabet::load(const unsigned char* png, size_t pngSize, const unsigned char* json, size_t jsonSize)
    {
        atlas.load(png, pngSize, json, jsonSize);

        for (const auto& [name, rect] : atlas.getFrames())
        {
            char c = glyphChar(name.substr(0, name.size() - 4));
            if (c != '\0')
            {
                glyphs[c] = rect;
            }
        }
    }

    float Alphabet::width(const std::string& text, float scale) const
    {
        float total = 0.0f;
        for (char c : text)
        {
            if (static_cast<unsigned char>(c) >= 128)
            {
                continue;
            }

            auto it = glyphs.find(c);
            total += (it != glyphs.end() ? it->second.w : kSpaceWidth) + kLetterGap;
        }

        return total * scale;
    }

    void Alphabet::draw(Render::Renderer& renderer, const std::string& text, float x, float baseline, float scaleX, float scaleY, float clipLeft, float clipRight) const
    {
        for (char c : text)
        {
            if (static_cast<unsigned char>(c) >= 128)
            {
                continue;
            }

            auto it = glyphs.find(c);
            if (it == glyphs.end())
            {
                x += (kSpaceWidth + kLetterGap) * scaleX;
                continue;
            }

            const Rect& glyph = it->second;
            float left = std::max(x, clipLeft);
            float right = std::min(x + glyph.w * scaleX, clipRight);
            if (right > left)
            {
                Rect visible{ glyph.x + (left - x) / scaleX, glyph.y, (right - left) / scaleX, glyph.h };
                atlas.draw(renderer, visible, left, baseline + (glyphDrop(c, glyph) - glyph.h) * scaleY, right - left, glyph.h * scaleY);
            }

            x += (glyph.w + kLetterGap) * scaleX;
        }
    }

    void Alphabet::drawScrolling(Render::Renderer& renderer, const std::string& text, float x, float baseline, float maxWidth, float time, float scale) const
    {
        float textWidth = width(text, scale);
        if (textWidth <= maxWidth)
        {
            draw(renderer, text, x, baseline, scale, scale);
            return;
        }

        float cycle = textWidth + kScrollGap * scale;
        float speed = kScrollSpeed * scale;
        float offset = std::max(0.0f, std::fmod(time, kScrollPause + cycle / speed) - kScrollPause) * speed;
        draw(renderer, text, x - offset, baseline, scale, scale, x, x + maxWidth);
        draw(renderer, text, x - offset + cycle, baseline, scale, scale, x, x + maxWidth);
    }
}
