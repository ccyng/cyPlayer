/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#include "Song.h"
#include "Texture.h"
#include "Utils/StringTools.h"

#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

#include <algorithm>
#include <cstring>
#include <format>
#include <fstream>
#include <map>

namespace mp
{
    namespace
    {
        namespace fs = std::filesystem;

        std::string decodeId3Text(const std::string& data)
        {
            std::string result;
            if (data.empty())
            {
                return result;
            }

            unsigned char encoding = static_cast<unsigned char>(data[0]);
            if (encoding == 1 || encoding == 2)
            {
                bool little = encoding == 1 && data.size() > 2 && static_cast<unsigned char>(data[1]) == 0xFF;
                for (size_t i = encoding == 1 ? 3 : 1; i + 1 < data.size(); i += 2)
                {
                    unsigned int a = static_cast<unsigned char>(data[i]);
                    unsigned int b = static_cast<unsigned char>(data[i + 1]);
                    unsigned int c = little ? (a | b << 8) : (a << 8 | b);
                    if (c == 0)
                    {
                        break;
                    }

                    if (c < 128)
                    {
                        result += static_cast<char>(c);
                    }
                }

                return result;
            }

            for (size_t i = 1; i < data.size() && data[i] != '\0'; ++i)
            {
                result += data[i];
            }

            return result;
        }

        void readId3(const fs::path& path, std::string& title, std::string& artist)
        {
            std::ifstream file(path, std::ios::binary);
            unsigned char header[10]{};
            if (!file.read(reinterpret_cast<char*>(header), 10) || std::memcmp(header, "ID3", 3) != 0 || header[3] < 3)
            {
                return;
            }

            auto number = [](const unsigned char* p, bool syncsafe)
            {
                size_t shift = syncsafe ? 7 : 8;
                return (static_cast<size_t>(p[0]) << shift * 3) | (static_cast<size_t>(p[1]) << shift * 2) | (static_cast<size_t>(p[2]) << shift) | p[3];
            };

            bool version4 = header[3] == 4;
            std::string tag(number(header + 6, true), '\0');
            file.read(tag.data(), static_cast<std::streamsize>(tag.size()));

            size_t pos = 0;
            while (pos + 10 <= tag.size() && tag[pos] != '\0')
            {
                std::string id = tag.substr(pos, 4);
                size_t size = number(reinterpret_cast<const unsigned char*>(tag.data()) + pos + 4, version4);
                if (pos + 10 + size > tag.size())
                {
                    break;
                }

                if (id == "TIT2")
                {
                    title = decodeId3Text(tag.substr(pos + 10, size));
                }
                else if (id == "TPE1")
                {
                    artist = decodeId3Text(tag.substr(pos + 10, size));
                }

                pos += 10 + size;
            }
        }

        void readVorbisComments(const fs::path& path, std::string& title, std::string& artist)
        {
            stb_vorbis* vorbis = stb_vorbis_open_filename(path.string().c_str(), nullptr, nullptr);
            if (vorbis == nullptr)
            {
                return;
            }

            stb_vorbis_comment comment = stb_vorbis_get_comment(vorbis);
            for (int i = 0; i < comment.comment_list_length; ++i)
            {
                std::string entry = comment.comment_list[i];
                size_t split = entry.find('=');
                if (split == std::string::npos)
                {
                    continue;
                }

                std::string key = Utils::StringTools::ToLower(entry.substr(0, split));
                if (key == "title")
                {
                    title = entry.substr(split + 1);
                }
                else if (key == "artist")
                {
                    artist = entry.substr(split + 1);
                }
            }

            stb_vorbis_close(vorbis);
        }

        bool isAudio(const fs::path& path)
        {
            std::string extension = Utils::StringTools::ToLower(path.extension().string());
            return extension == ".mp3" || extension == ".ogg";
        }

        std::string matchKey(const fs::path& path)
        {
            std::string key = Utils::StringTools::ToLower(path.stem().string());
            std::erase(key, ' ');
            return key;
        }
    }

    const Render::GLTexture& Song::getThumbnail()
    {
        if (!thumbnailLoaded)
        {
            thumbnailLoaded = true;
            if (!thumbnailPath.empty() && thumbnail.LoadFromFile(thumbnailPath.string()))
            {
                smoothTexture(thumbnail);
            }
        }

        return thumbnail;
    }

    std::vector<Song> loadFolder(const std::filesystem::path& folder, bool root)
    {
        std::error_code error;
        std::map<std::string, fs::path> thumbnails;
        for (const auto& entry : fs::directory_iterator(folder / "thumbnails", error))
        {
            if (entry.is_regular_file())
            {
                thumbnails[matchKey(entry.path())] = entry.path();
            }
        }

        std::vector<Song> folders;
        std::vector<Song> songs;
        for (const auto& entry : fs::directory_iterator(folder, error))
        {
            if (entry.is_directory() && entry.path().filename() != "thumbnails")
            {
                int count = 0;
                for (const auto& file : fs::directory_iterator(entry.path(), error))
                {
                    count += file.is_regular_file() && isAudio(file.path()) ? 1 : 0;
                }

                Song playlist;
                playlist.path = entry.path();
                playlist.title = entry.path().filename().string();
                playlist.artist = std::format("{} song{}", count, count == 1 ? "" : "s");
                playlist.folder = true;
                if (fs::exists(entry.path() / "thumbnail.png", error))
                {
                    playlist.thumbnailPath = entry.path() / "thumbnail.png";
                }

                folders.push_back(std::move(playlist));
                continue;
            }

            if (!entry.is_regular_file() || !isAudio(entry.path()))
            {
                continue;
            }

            Song song;
            song.path = entry.path();
            song.title = entry.path().stem().string();
            song.artist = "Unknown";

            if (Utils::StringTools::ToLower(entry.path().extension().string()) == ".mp3")
            {
                readId3(song.path, song.title, song.artist);
            }
            else
            {
                readVorbisComments(song.path, song.title, song.artist);
            }

            auto thumbnail = thumbnails.find(matchKey(song.path));
            if (thumbnail != thumbnails.end())
            {
                song.thumbnailPath = thumbnail->second;
            }

            songs.push_back(std::move(song));
        }

        auto byName = [](const Song& a, const Song& b) { return a.path.filename() < b.path.filename(); };
        std::sort(folders.begin(), folders.end(), byName);
        std::sort(songs.begin(), songs.end(), byName);

        std::vector<Song> entries;
        if (!root)
        {
            Song back;
            back.path = folder.parent_path();
            back.title = "Back";
            back.folder = true;
            entries.push_back(std::move(back));
        }

        for (Song& playlist : folders)
        {
            entries.push_back(std::move(playlist));
        }

        for (Song& song : songs)
        {
            entries.push_back(std::move(song));
        }

        return entries;
    }
}
