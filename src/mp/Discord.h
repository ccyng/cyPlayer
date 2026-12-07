/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

#include "ImageHost.h"
#include "Song.h"

#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>

namespace mp
{
    class Discord
    {
    public:
        ~Discord();

        void start(const std::string& id, const std::filesystem::path& songsRoot);
        void setActivity(const Track& track, double position, double length, bool playing);

    private:
        struct Activity
        {
            Track track;
            int64_t start = 0;
            int64_t end = 0;
        };

        void run();
        bool connect();
        void disconnect();
        bool send(const Activity& activity);
        bool write(int opcode, const std::string& json);
        bool read();
        bool transfer(char* data, size_t size, bool sending);

        std::string clientId;
        ImageHost imageHost;
        Activity activity;
        intptr_t connection = -1;
        int nonce = 0;

        std::mutex mutex;
        std::condition_variable wake;
        bool changed = false;
        bool stopping = false;
        std::thread thread;
    };
}
