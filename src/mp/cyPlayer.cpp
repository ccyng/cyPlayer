/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#include "cyPlayer.h"
#include "embed.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <format>

namespace mp
{
    namespace
    {
        constexpr float kViewLeft = 200.0f;
        constexpr float kViewWidth = 860.0f;
        constexpr float kStageHeight = 720.0f;
        constexpr float kCheckerSize = 60.0f;
        constexpr float kCheckerSpeed = 20.0f;

        constexpr float kControlScale = 1.3f;
        constexpr float kControlOffsetX = 630.0f - 677.1f * kControlScale;
        constexpr float kControlOffsetY = 490.0f - 386.5f * kControlScale;

        constexpr Rect kSkipBack{ 485.55f, 527.05f, 85.0f, 74.0f };
        constexpr Rect kPlayPause{ 596.15f, 527.05f, 85.0f, 74.0f };
        constexpr Rect kSkipForward{ 710.3f, 527.05f, 85.0f, 74.0f };
        constexpr Rect kShuffle{ 363.75f, 621.6f, 38.0f, 54.0f };
        constexpr Rect kLoop{ 857.9f, 634.6f, 39.0f, 41.0f };

        constexpr float kTrackLeft = 534.95f;
        constexpr float kTrackRight = 767.95f;
        constexpr float kTrackY = 427.5f;
        constexpr Rect kTrackArea{ kTrackLeft - 15.0f, kTrackY - 25.0f, kTrackRight - kTrackLeft + 30.0f, 50.0f };

        constexpr float kVolumeLeft = 538.85f;
        constexpr float kVolumeRight = 752.85f;
        constexpr float kVolumeY = 647.75f;
        constexpr Rect kVolumeArea{ kVolumeLeft - 15.0f, kVolumeY - 20.0f, kVolumeRight - kVolumeLeft + 30.0f, 40.0f };

        constexpr float kThumbX = 340.0f;
        constexpr float kThumbY = 165.0f;
        constexpr float kThumbW = 260.0f;
        constexpr float kThumbH = 236.0f;
        constexpr float kThumbStepX = -20.0f;
        constexpr float kThumbStepY = 240.0f;
        constexpr float kThumbAlpha[] = { 1.0f, 0.27f, 0.0f };

        constexpr float kTiltDegrees = 40.0f;
        constexpr float kTiltFocus = 1.3f;
        constexpr int kTiltStrips = 48;

        constexpr float kTextX = 779.45f;
        constexpr float kTextScale = 0.7f;
        constexpr float kTitleBaseline = 118.0f;
        constexpr float kArtistBaseline = 224.0f;

        const std::string kFolderSprite = "folderBase instance 10000";
        const std::string kDiscordClientId = "1579179086499020823";

        float tiltScale(float t)
        {
            float sine = std::sin(kTiltDegrees * 3.14159265f / 180.0f);
            float nearScale = kTiltFocus / (kTiltFocus - 0.5f * sine);
            return kTiltFocus / (kTiltFocus + t * sine) / nearScale;
        }

        float tiltX(float t, float w)
        {
            return t * w * std::cos(kTiltDegrees * 3.14159265f / 180.0f) * tiltScale(t);
        }

        Rect tiltBounds(float cx, float cy, float w, float h)
        {
            float left = cx + tiltX(-0.5f, w);
            float right = cx + tiltX(0.5f, w);
            return Rect{ left, cy - h * 0.5f, right - left, h };
        }

        std::string formatTime(float seconds)
        {
            int total = static_cast<int>(seconds);
            return std::format("{}:{:02}", total / 60, total % 60);
        }
    }

    cyPlayer::cyPlayer(const std::filesystem::path& directory)
    : Base::Game("cyPlayer", 432, 545) // don't even ask :sob:
    {
        glfwSetWindowAttrib(renderer.GetWindow(), GLFW_RESIZABLE, GLFW_FALSE);

        float zoom = static_cast<float>(renderer.GetWidth()) / kViewWidth;
        camera.SetZoom(zoom);
        camera.SetPosition(kViewLeft, (kStageHeight - static_cast<float>(renderer.GetHeight()) / zoom) * 0.5f);

        ui.load(musicPlayerUI_png, sizeof(musicPlayerUI_png), musicPlayerUI_json, sizeof(musicPlayerUI_json));
        alphabet.load(musicPlayerText_png, sizeof(musicPlayerText_png), musicPlayerText_json, sizeof(musicPlayerText_json));

        audio.setVolume(volume);

        songsRoot = directory / "songs";
        openFolder(songsRoot);
        discord.start(kDiscordClientId, songsRoot);
    }

    void cyPlayer::openFolder(const std::filesystem::path& folder)
    {
        std::filesystem::path previous = currentFolder;
        currentFolder = folder;
        entries = loadFolder(folder, folder == songsRoot);
        selected = 0;

        for (int i = 0; i < static_cast<int>(entries.size()); ++i)
        {
            if (entries[static_cast<size_t>(i)].path == playingPath)
            {
                selected = i;
                break;
            }

            if (entries[static_cast<size_t>(i)].path == previous)
            {
                selected = i;
            }
        }

        scroll = static_cast<float>(selected);
        marqueeTime = 0.0f;
    }

    void cyPlayer::select(int index)
    {
        if (entries.empty())
        {
            return;
        }

        int count = static_cast<int>(entries.size());
        selected = (index % count + count) % count;
        marqueeTime = 0.0f;

        const Song& entry = entries[static_cast<size_t>(selected)];
        if (!entry.folder && entry.path == playingPath)
        {
            playing = true;
            audio.restart();
        }
    }

    void cyPlayer::startFromView(int index)
    {
        queue.clear();
        int position = 0;
        for (const Song& entry : entries)
        {
            if (entry.folder)
            {
                continue;
            }

            if (entry.path == entries[static_cast<size_t>(index)].path)
            {
                position = static_cast<int>(queue.size());
            }

            queue.push_back(entry);
        }

        playQueue(position);
    }

    void cyPlayer::playQueue(int position)
    {
        queuePosition = position;
        playingPath = queue[static_cast<size_t>(position)].path;
        playing = true;

        if (audio.load(playingPath))
        {
            audio.play();
        }

        for (int i = 0; i < static_cast<int>(entries.size()); ++i)
        {
            if (entries[static_cast<size_t>(i)].path == playingPath && selected != i)
            {
                selected = i;
                marqueeTime = 0.0f;
            }
        }
    }

    void cyPlayer::skip(int direction)
    {
        if (queue.empty())
        {
            select(selected + direction);
            return;
        }

        int count = static_cast<int>(queue.size());
        int next = ((queuePosition + direction) % count + count) % count;

        if (shuffling && direction > 0 && count > 1)
        {
            std::uniform_int_distribution<int> pick(0, count - 2);
            next = pick(random);
            if (next >= queuePosition)
            {
                ++next;
            }
        }

        playQueue(next);
    }

    void cyPlayer::handleInput()
    {
        float zoom = camera.GetZoom();
        float mouseX = events.GetMouseX() / zoom + camera.GetX();
        float mouseY = events.GetMouseY() / zoom + camera.GetY();
        float controlX = (mouseX - kControlOffsetX) / kControlScale;
        float controlY = (mouseY - kControlOffsetY) / kControlScale;

        if (events.GetScrollY() != 0.0f)
        {
            select(selected - (events.GetScrollY() > 0.0f ? 1 : -1));
        }

        if (events.IsMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT))
        {
            if (kSkipBack.contains(controlX, controlY))
            {
                skip(-1);
            }
            else if (kSkipForward.contains(controlX, controlY))
            {
                skip(1);
            }
            else if (kPlayPause.contains(controlX, controlY))
            {
                playing = !playing;
                playing ? audio.play() : audio.pause();
            }
            else if (kShuffle.contains(controlX, controlY))
            {
                shuffling = !shuffling;
            }
            else if (kLoop.contains(controlX, controlY))
            {
                looping = !looping;
            }
            else if (kTrackArea.contains(controlX, controlY))
            {
                dragging = 1;
            }
            else if (kVolumeArea.contains(controlX, controlY))
            {
                dragging = 2;
            }
            else
            {
                for (int i = 0; i < static_cast<int>(entries.size()); ++i)
                {
                    float d = static_cast<float>(i) - scroll;
                    if (std::abs(d) >= 2.0f || !tiltBounds(kThumbX + kThumbStepX * d, kThumbY + kThumbStepY * d, kThumbW, kThumbH).contains(mouseX, mouseY))
                    {
                        continue;
                    }

                    if (i == selected && entries[static_cast<size_t>(i)].folder)
                    {
                        openFolder(entries[static_cast<size_t>(i)].path);
                    }
                    else
                    {
                        select(i);
                    }

                    break;
                }
            }
        }

        if (!events.IsMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT))
        {
            dragging = 0;
        }

        if (dragging == 1)
        {
            audio.seek(std::clamp((controlX - kTrackLeft) / (kTrackRight - kTrackLeft), 0.0f, 1.0f));
        }
        else if (dragging == 2)
        {
            volume = std::clamp((controlX - kVolumeLeft) / (kVolumeRight - kVolumeLeft), 0.0f, 1.0f);
            audio.setVolume(volume);
        }
    }

    void cyPlayer::update(float deltaTime)
    {
        handleInput();

        scroll += (static_cast<float>(selected) - scroll) * std::min(1.0f, deltaTime * 10.0f);
        marqueeTime += deltaTime;

        if (!entries.empty())
        {
            const Song& entry = entries[static_cast<size_t>(selected)];
            if (!entry.folder && entry.path != playingPath && std::abs(scroll - static_cast<float>(selected)) < 0.05f)
            {
                startFromView(selected);
            }
        }

        if (playing && audio.atEnd())
        {
            looping ? audio.restart() : skip(1);
        }

        updatePresence();

        drawBackground(deltaTime);
        drawThumbnails();
        drawControls();
        drawSongInfo();
    }

    void cyPlayer::updatePresence()
    {
        double start = glfwGetTime() - audio.getPosition();
        bool unchanged = playingPath == presencePath && playing == presencePlaying && (!playing || std::abs(start - presenceStart) < 2.0);
        if (dragging == 1 || queuePosition < 0 || unchanged)
        {
            return;
        }

        presencePath = playingPath;
        presencePlaying = playing;
        presenceStart = start;

        const Track& track = queue[static_cast<size_t>(queuePosition)];
        discord.setActivity(track, audio.getPosition(), audio.getLength(), playing);
    }

    void cyPlayer::drawBackground(float deltaTime)
    {
        float viewWidth = static_cast<float>(renderer.GetWidth()) / camera.GetZoom();
        float viewHeight = static_cast<float>(renderer.GetHeight()) / camera.GetZoom();
        renderer.DrawQuad(camera.GetX(), camera.GetY(), viewWidth, viewHeight, Render::Color{ 0.6f, 0.6f, 0.6f, 1.0f });

        backgroundTime += deltaTime;
        float offset = std::fmod(backgroundTime * kCheckerSpeed, kCheckerSize * 2.0f);
        for (int row = -2; static_cast<float>(row) * kCheckerSize < viewHeight; ++row)
        {
            for (int col = -2; static_cast<float>(col) * kCheckerSize < viewWidth; ++col)
            {
                if (((row + col) & 1) == 0)
                {
                    renderer.DrawQuad(camera.GetX() + static_cast<float>(col) * kCheckerSize + offset, camera.GetY() + static_cast<float>(row) * kCheckerSize + offset, kCheckerSize, kCheckerSize, Render::Color{ 0.53f, 0.53f, 0.53f, 1.0f });
                }
            }
        }
    }

    void cyPlayer::drawThumbnails()
    {
        for (int i = 0; i < static_cast<int>(entries.size()); ++i)
        {
            float d = static_cast<float>(i) - scroll;
            float distance = std::abs(d);
            if (distance >= 2.0f)
            {
                continue;
            }

            int step = static_cast<int>(distance);
            float alpha = kThumbAlpha[step] + (kThumbAlpha[step + 1] - kThumbAlpha[step]) * (distance - static_cast<float>(step));
            float cx = kThumbX + kThumbStepX * d;
            float cy = kThumbY + kThumbStepY * d;

            Song& entry = entries[static_cast<size_t>(i)];
            const Render::GLTexture& thumbnail = entry.getThumbnail();
            if (thumbnail.GetID() != 0)
            {
                drawTilted(&thumbnail, Rect{ 0.0f, 0.0f, 1.0f, 1.0f }, cx, cy, kThumbW, kThumbH, Render::Color{ 1.0f, 1.0f, 1.0f, alpha });
            }
            else if (entry.folder)
            {
                Rect uv = ui.getUV(kFolderSprite);
                float aspect = (uv.h * static_cast<float>(ui.getTexture().GetHeight())) / (uv.w * static_cast<float>(ui.getTexture().GetWidth()));
                drawTilted(&ui.getTexture(), uv, cx, cy, kThumbW, kThumbW * aspect, Render::Color{ 1.0f, 1.0f, 1.0f, alpha });
            }
            else
            {
                drawTilted(nullptr, Rect{}, cx, cy, kThumbW, kThumbH, Render::Color{ 0.2f, 0.2f, 0.2f, alpha });
            }
        }
    }

    void cyPlayer::drawTilted(const Render::GLTexture* texture, const Rect& uv, float cx, float cy, float w, float h, const Render::Color& color)
    {
        for (int i = 0; i < kTiltStrips; ++i)
        {
            float t0 = static_cast<float>(i) / kTiltStrips - 0.5f;
            float t1 = static_cast<float>(i + 1) / kTiltStrips - 0.5f;
            float x0 = cx + tiltX(t0, w);
            float x1 = cx + tiltX(t1, w);
            float height = h * (tiltScale(t0) + tiltScale(t1)) * 0.5f;
            float y = cy - height * 0.5f;

            if (texture != nullptr)
            {
                renderer.DrawQuad(x0, y, x1 - x0, height, *texture, uv.x + uv.w * (t0 + 0.5f), uv.y, uv.x + uv.w * (t1 + 0.5f), uv.y + uv.h, color);
            }
            else
            {
                renderer.DrawQuad(x0, y, x1 - x0, height, color);
            }
        }
    }

    void cyPlayer::drawControl(const std::string& name, float x, float y, float scale)
    {
        ui.draw(renderer, name, x * kControlScale + kControlOffsetX, y * kControlScale + kControlOffsetY, scale * kControlScale);
    }

    void cyPlayer::drawControls()
    {
        drawControl("posTracker instance 10000", 498.95f, 386.5f);
        drawControl("buttonSkipB instance 10000", kSkipBack.x, kSkipBack.y);
        drawControl(playing ? "buttonPlayPause instance 10000" : "buttonPlayPause instance 10001", kPlayPause.x, kPlayPause.y);
        drawControl("buttonSkipF instance 10000", kSkipForward.x, kSkipForward.y);
        drawControl(shuffling ? "buttonShuffle instance 10000" : "buttonShuffle instance 10001", kShuffle.x, kShuffle.y);
        drawControl(looping ? "buttonLoop instance 10000" : "buttonLoop instance 10001", kLoop.x, kLoop.y);
        drawControl("volControlFulll instance 10000", 456.85f, 626.75f);
        drawControl("companionConnectButton instance 10000", 946.45f, 635.85f);

        float position = audio.getPosition();
        float length = audio.getLength();
        float progress = length > 0.0f ? std::clamp(position / length, 0.0f, 1.0f) : 0.0f;

        drawControl("uiSlider instance 10000", kTrackLeft + (kTrackRight - kTrackLeft) * progress - 7.0f, kTrackY - 17.5f);
        drawControl("uiSlider instance 20000", kVolumeLeft + (kVolumeRight - kVolumeLeft) * volume - 4.8f, kVolumeY - 12.25f, 0.48f);

        std::string time = formatTime(position) + "-" + formatTime(length);
        float timeX = ((kTrackLeft + kTrackRight) * 0.5f - alphabet.width(time, 0.648f) * 0.5f) * kControlScale + kControlOffsetX;
        alphabet.draw(renderer, time, timeX, 512.0f * kControlScale + kControlOffsetY, 0.648f * kControlScale, 0.589f * kControlScale);
    }

    void cyPlayer::drawSongInfo()
    {
        ui.draw(renderer, "songTitleIcon instance 10000", 706.1f, 67.45f);
        ui.draw(renderer, "songArtistIcon instance 10000", 694.1f, 163.9f);

        float maxWidth = camera.GetX() + static_cast<float>(renderer.GetWidth()) / camera.GetZoom() - 15.0f - kTextX;
        if (entries.empty())
        {
            alphabet.drawScrolling(renderer, "No songs found!", kTextX, kTitleBaseline, maxWidth, marqueeTime, kTextScale);
            return;
        }

        const Song& entry = entries[static_cast<size_t>(selected)];
        alphabet.drawScrolling(renderer, entry.title, kTextX, kTitleBaseline, maxWidth, marqueeTime, kTextScale);
        alphabet.drawScrolling(renderer, entry.artist, kTextX, kArtistBaseline, maxWidth, marqueeTime, kTextScale);
    }
}
