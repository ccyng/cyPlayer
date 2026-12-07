/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#include "Discord.h"
#include "Utils/Logging.h"

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <format>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
#endif

namespace mp
{
    namespace
    {
        constexpr int kListening = 2;
        constexpr int kShowDetails = 2;
        constexpr int kCloseOpcode = 2;
        constexpr auto kRetryDelay = std::chrono::seconds(15);

        std::string escape(const std::string& text)
        {
            std::string result = "\"";
            for (char c : text)
            {
                if (c == '"' || c == '\\')
                {
                    result += '\\';
                    result += c;
                }
                else if (static_cast<unsigned char>(c) < 0x20)
                {
                    result += std::format("\\u{:04x}", static_cast<int>(c));
                }
                else
                {
                    result += c;
                }
            }

            return result + "\"";
        }

        int64_t now()
        {
            return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        }

        int processId()
        {
#ifdef _WIN32
            return static_cast<int>(GetCurrentProcessId());
#else
            return static_cast<int>(getpid());
#endif
        }
    }

    Discord::~Discord()
    {
        {
            std::lock_guard lock(mutex);
            stopping = true;
        }

        wake.notify_one();
        if (thread.joinable())
        {
            thread.join();
        }

        disconnect();
    }

    void Discord::start(const std::string& id, const std::filesystem::path& songsRoot)
    {
        clientId = id;
        imageHost.open(songsRoot);
        if (clientId.empty())
        {
            LOG_WARNING("Discord: no client id set");
        }

        thread = std::thread(&Discord::run, this);
    }

    void Discord::setActivity(const Track& track, double position, double length, bool playing)
    {
        {
            std::lock_guard lock(mutex);
            activity.track = track;
            activity.start = playing ? now() - static_cast<int64_t>(position * 1000.0) : 0;
            activity.end = playing ? activity.start + static_cast<int64_t>(length * 1000.0) : 0;
            changed = true;
        }

        wake.notify_one();
    }

    void Discord::run()
    {
        std::unique_lock lock(mutex);
        while (!stopping)
        {
            wake.wait_for(lock, kRetryDelay, [this] { return stopping || changed; });
            if (stopping || (!changed && connection != -1) || activity.track.path.empty())
            {
                continue;
            }

            Activity next = activity;
            changed = false;
            lock.unlock();

            const std::filesystem::path& thumbnail = next.track.thumbnailPath;
            bool uploaded = false;
            if (!(connection != -1 || connect()) || !send(next))
            {
                LOG_WARNING("Discord: could not set activity, retrying later");
                disconnect();
            }

            if (!thumbnail.empty() && imageHost.find(thumbnail).empty())
            {
                uploaded = !imageHost.upload(thumbnail).empty();
            }

            lock.lock();
            changed = changed || uploaded;
        }
    }

    bool Discord::connect()
    {
        for (int i = 0; i < 10 && connection == -1; ++i)
        {
#ifdef _WIN32
            HANDLE pipe = CreateFileA(std::format("\\\\.\\pipe\\discord-ipc-{}", i).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            if (pipe != INVALID_HANDLE_VALUE)
            {
                connection = reinterpret_cast<intptr_t>(pipe);
            }
#else
            const char* base = std::getenv("XDG_RUNTIME_DIR");
            for (const char* name : { "TMPDIR", "TMP", "TEMP" })
            {
                base = base != nullptr ? base : std::getenv(name);
            }

            for (const char* folder : { "", "/app/com.discordapp.Discord", "/snap.discord" })
            {
                sockaddr_un address{};
                address.sun_family = AF_UNIX;
                std::snprintf(address.sun_path, sizeof(address.sun_path), "%s%s/discord-ipc-%d", base != nullptr ? base : "/tmp", folder, i);

                int socket = ::socket(AF_UNIX, SOCK_STREAM, 0);
                if (::connect(socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0)
                {
                    connection = socket;
                    break;
                }

                close(socket);
            }
#endif
        }

        if (connection == -1)
        {
            LOG_WARNING("Discord: no IPC socket found, is Discord running?");
            return false;
        }

        LOG_INFO("Discord: connected");

        return write(0, std::format("{{\"v\":1,\"client_id\":{}}}", escape(clientId))) && read();
    }

    void Discord::disconnect()
    {
        if (connection == -1)
        {
            return;
        }

#ifdef _WIN32
        CloseHandle(reinterpret_cast<HANDLE>(connection));
#else
        close(static_cast<int>(connection));
#endif
        connection = -1;
    }

    bool Discord::send(const Activity& activity)
    {
        const Track& track = activity.track;
        std::string json = std::format("{{\"type\":{},\"status_display_type\":{},\"details\":{},\"state\":{}", kListening, kShowDetails, escape(track.title), escape(track.artist));

        std::string link = track.thumbnailPath.empty() ? "" : imageHost.find(track.thumbnailPath);
        LOG_INFO_FMT("Discord: setting activity \"{}\" image \"{}\"", track.title, link);
        if (!link.empty())
        {
            json += std::format(",\"assets\":{{\"large_image\":{},\"large_text\":{}}}", escape(link), escape(track.title));
        }

        if (activity.end > activity.start)
        {
            json += std::format(",\"timestamps\":{{\"start\":{},\"end\":{}}}", activity.start, activity.end);
        }

        json = std::format("{{\"cmd\":\"SET_ACTIVITY\",\"nonce\":\"{}\",\"args\":{{\"pid\":{},\"activity\":{}}}}}}}", ++nonce, processId(), json);
        return write(1, json) && read();
    }

    bool Discord::write(int opcode, const std::string& json)
    {
        int32_t header[2] = { opcode, static_cast<int32_t>(json.size()) };
        std::string frame(sizeof(header), '\0');
        std::memcpy(frame.data(), header, sizeof(header));
        frame += json;
        return transfer(frame.data(), frame.size(), true);
    }

    bool Discord::read()
    {
        int32_t header[2]{};
        if (!transfer(reinterpret_cast<char*>(header), sizeof(header), false) || header[1] < 0)
        {
            return false;
        }

        std::string payload(static_cast<size_t>(header[1]), '\0');
        if (!transfer(payload.data(), payload.size(), false))
        {
            return false;
        }

        if (header[0] == kCloseOpcode || payload.find("\"evt\":\"ERROR\"") != std::string::npos)
        {
            LOG_ERROR_FMT("Discord: {}", payload);
        }

        return header[0] != kCloseOpcode;
    }

    bool Discord::transfer(char* data, size_t size, bool sending)
    {
        while (size > 0)
        {
#ifdef _WIN32
            DWORD done = 0;
            HANDLE pipe = reinterpret_cast<HANDLE>(connection);
            bool ok = sending ? WriteFile(pipe, data, static_cast<DWORD>(size), &done, nullptr) : ReadFile(pipe, data, static_cast<DWORD>(size), &done, nullptr);
            if (!ok || done == 0)
            {
                return false;
            }
#else
            ssize_t done = sending ? ::send(static_cast<int>(connection), data, size, MSG_NOSIGNAL) : recv(static_cast<int>(connection), data, size, 0);
            if (done <= 0)
            {
                return false;
            }
#endif
            data += done;
            size -= static_cast<size_t>(done);
        }

        return true;
    }
}
