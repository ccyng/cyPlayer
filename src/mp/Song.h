/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

#include "Render/OpenGL/GLTexture.h"

#include <filesystem>
#include <string>
#include <vector>

namespace mp
{
    struct Track
    {
        std::filesystem::path path;
        std::filesystem::path thumbnailPath;
        std::string title;
        std::string artist;
    };

    struct Song : Track
    {
        bool folder = false;

        const Render::GLTexture& getThumbnail();

    private:
        Render::GLTexture thumbnail;
        bool thumbnailLoaded = false;
    };

    std::vector<Song> loadFolder(const std::filesystem::path& folder, bool root);
}
