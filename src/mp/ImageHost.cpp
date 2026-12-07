/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#include "ImageHost.h"
#include "Utils/Logging.h"
#include "Utils/StringTools.h"

#include <cctype>
#include <cstdio>
#include <format>
#include <fstream>

namespace mp
{
    namespace
    {
        const std::string kArchiveName = "links.txt";
        const std::string kUploadUrl = "https://freeimage.host/api/1/upload";
        const std::string kApiKey = "6d207e02198a847aa98d0a2a901485a5";

        std::string quote(const std::string& text)
        {
#ifdef _WIN32
            std::string result = "\"";
            for (char c : text)
            {
                result += c == '"' ? std::string("\\\"") : std::string(1, c);
            }

            return result + "\"";
#else
            std::string result = "'";
            for (char c : text)
            {
                result += c == '\'' ? std::string("'\\''") : std::string(1, c);
            }

            return result + "'";
#endif
        }

        std::string run(const std::string& command)
        {
#ifdef _WIN32
            FILE* pipe = _popen(command.c_str(), "r");
#else
            FILE* pipe = popen(command.c_str(), "r");
#endif
            if (pipe == nullptr)
            {
                return "";
            }

            std::string output;
            char buffer[256];
            while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr)
            {
                output += buffer;
            }

#ifdef _WIN32
            _pclose(pipe);
#else
            pclose(pipe);
#endif
            return output;
        }

        std::string send(const std::filesystem::path& file)
        {
            LOG_INFO_FMT("ImageHost: uploading {}", file.generic_string());
            std::string source = "source=@\"" + file.generic_string() + "\"";
            std::string link = run(std::format("curl -sS --max-time 30 -F key={} -F action=upload -F format=txt -F {} {}", kApiKey, quote(source), kUploadUrl));
            while (!link.empty() && std::isspace(static_cast<unsigned char>(link.back())))
            {
                link.pop_back();
            }

            if (!link.starts_with("https://"))
            {
                LOG_ERROR_FMT("ImageHost: upload failed: \"{}\"", link);
                return "";
            }

            std::string headers = Utils::StringTools::ToLower(run("curl -sSI --max-time 15 " + quote(link)));
            if (headers.find("content-length:") == std::string::npos || headers.find("content-length: 0\r") != std::string::npos)
            {
                LOG_WARNING_FMT("ImageHost: {} is empty", link);
                return "";
            }

            LOG_INFO_FMT("ImageHost: uploaded {}", link);
            return link;
        }
    }

    void ImageHost::open(const std::filesystem::path& folder)
    {
        root = folder;
        links.clear();

        std::ifstream archive(root / kArchiveName);
        LOG_INFO_FMT("ImageHost: archive {}", (root / kArchiveName).generic_string());
        std::string line;
        while (std::getline(archive, line))
        {
            size_t split = line.find('\t');
            if (split != std::string::npos)
            {
                links[line.substr(0, split)] = line.substr(split + 1);
            }
        }
    }

    std::string ImageHost::key(const std::filesystem::path& file) const
    {
        return file.lexically_relative(root).generic_string();
    }

    std::string ImageHost::find(const std::filesystem::path& file) const
    {
        auto it = links.find(key(file));
        return it != links.end() ? it->second : "";
    }

    std::string ImageHost::upload(const std::filesystem::path& file)
    {
        std::string name = key(file);
        if (!failed.insert(name).second)
        {
            LOG_WARNING_FMT("ImageHost: skipping {}, it already failed", name);
            return "";
        }

        std::string link = send(file);
        if (link.empty())
        {
            return "";
        }

        failed.erase(name);
        links[name] = link;
        std::ofstream archive(root / kArchiveName, std::ios::app);
        archive << name << '\t' << link << '\n';
        if (!archive)
        {
            LOG_ERROR_FMT("ImageHost: could not write {}", (root / kArchiveName).generic_string());
        }

        return link;
    }
}
