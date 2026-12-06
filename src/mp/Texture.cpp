/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#include "Texture.h"

#include <glad/glad.h>
#include <stb_image.h>

namespace mp
{
    void smoothTexture(const Render::GLTexture& texture)
    {
        glBindTexture(GL_TEXTURE_2D, texture.GetID());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    bool loadTexture(Render::GLTexture& texture, const unsigned char* data, size_t size)
    {
        int width = 0;
        int height = 0;
        int channels = 0;
        stbi_uc* pixels = stbi_load_from_memory(data, static_cast<int>(size), &width, &height, &channels, 4);
        if (pixels == nullptr)
        {
            return false;
        }

        texture.LoadFromMemory(width, height, pixels);
        stbi_image_free(pixels);
        smoothTexture(texture);
        return true;
    }
}
