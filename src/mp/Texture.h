/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

#include "Render/OpenGL/GLTexture.h"

#include <cstddef>

namespace mp
{
    void smoothTexture(const Render::GLTexture& texture);
    bool loadTexture(Render::GLTexture& texture, const unsigned char* data, size_t size);
}
