/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>

namespace mp
{
    class ImageHost
    {
    public:
        void open(const std::filesystem::path& folder);
        std::string find(const std::filesystem::path& file) const;
        std::string upload(const std::filesystem::path& file);

    private:
        std::string key(const std::filesystem::path& file) const;

        std::filesystem::path root;
        std::map<std::string, std::string> links;
        std::set<std::string> failed;
    };
}
