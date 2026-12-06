/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

namespace mp
{
    struct Rect
    {
        float x = 0.0f;
        float y = 0.0f;
        float w = 0.0f;
        float h = 0.0f;

        bool contains(float px, float py) const
        {
            return px >= x && px <= x + w && py >= y && py <= y + h;
        }
    };
}
