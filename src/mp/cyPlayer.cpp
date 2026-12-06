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

        constexpr float kControlScale = 1.35f;
        constexpr float kControlOffsetX = 630.0f - 651.45f * kControlScale;
        constexpr float kControlOffsetY = 475.0f - 386.5f * kControlScale;

        constexpr Rect kSkipBack{ 485.55f, 527.05f, 85.0f, 74.0f };
        constexpr Rect kPlayPause{ 596.15f, 527.05f, 85.0f, 74.0f };
        constexpr Rect kSkipForward{ 710.3f, 527.05f, 85.0f, 74.0f };

        constexpr float kTrackLeft = 534.95f;
        constexpr float kTrackRight = 767.95f;
        constexpr float kTrackY = 427.5f;
        constexpr Rect kTrackArea{ kTrackLeft - 15.0f, kTrackY - 25.0f, kTrackRight - kTrackLeft + 30.0f, 50.0f };

        constexpr float kVolumeLeft = 538.85f;
        constexpr float kVolumeRight = 752.85f;
        constexpr float kVolumeY = 647.75f;
        constexpr Rect kVolumeArea{ kVolumeLeft - 15.0f, kVolumeY - 20.0f, kVolumeRight - kVolumeLeft + 30.0f, 40.0f };

        constexpr float kThumbX = 371.5f;
        constexpr float kThumbY = 161.0f;
        constexpr float kThumbW = 216.0f;
        constexpr float kThumbH = 196.0f;
        constexpr float kThumbStepX = -20.0f;
        constexpr float kThumbStepY = 205.0f;
        constexpr float kThumbBorder = 9.0f;
        constexpr float kThumbAlpha[] = { 1.0f, 0.27f, 0.0f };

        constexpr float kTextX = 779.45f;
        constexpr float kTextScale = 0.7f;
        constexpr float kTitleBaseline = 118.0f;
        constexpr float kArtistBaseline = 224.0f;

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
        songs = loadSongs(directory);
    }

    void cyPlayer::select(int index)
    {
        if (songs.empty())
        {
            return;
        }

        int count = static_cast<int>(songs.size());
        selected = (index % count + count) % count;
        playing = true;
        marqueeTime = 0.0f;

        if (selected == loaded)
        {
            audio.restart();
        }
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
                select(selected - 1);
            }
            else if (kSkipForward.contains(controlX, controlY))
            {
                select(selected + 1);
            }
            else if (kPlayPause.contains(controlX, controlY))
            {
                playing = !playing;
                playing ? audio.play() : audio.pause();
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
                for (int i = 0; i < static_cast<int>(songs.size()); ++i)
                {
                    float d = static_cast<float>(i) - scroll;
                    Rect thumb{ kThumbX + kThumbStepX * d - kThumbW * 0.5f, kThumbY + kThumbStepY * d - kThumbH * 0.5f, kThumbW, kThumbH };
                    if (std::abs(d) < 2.0f && thumb.contains(mouseX, mouseY))
                    {
                        select(i);
                    }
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

        if (!songs.empty() && loaded != selected && std::abs(scroll - static_cast<float>(selected)) < 0.05f)
        {
            loaded = selected;
            if (audio.load(songs[static_cast<size_t>(selected)].path) && playing)
            {
                audio.play();
            }
        }

        if (playing && loaded == selected && audio.atEnd())
        {
            select(selected + 1);
        }

        drawBackground(deltaTime);
        drawThumbnails();
        drawControls();
        drawSongInfo();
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
        for (int i = 0; i < static_cast<int>(songs.size()); ++i)
        {
            float d = static_cast<float>(i) - scroll;
            float distance = std::abs(d);
            if (distance >= 2.0f)
            {
                continue;
            }

            int step = static_cast<int>(distance);
            float alpha = kThumbAlpha[step] + (kThumbAlpha[step + 1] - kThumbAlpha[step]) * (distance - static_cast<float>(step));
            drawThumbnail(songs[static_cast<size_t>(i)], kThumbX + kThumbStepX * d, kThumbY + kThumbStepY * d, alpha);
        }
    }

    void cyPlayer::drawThumbnail(Song& song, float cx, float cy, float alpha)
    {
        float x = cx - kThumbW * 0.5f;
        float y = cy - kThumbH * 0.5f;
        Render::Color black{ 0.0f, 0.0f, 0.0f, alpha };

        const Render::GLTexture& thumbnail = song.getThumbnail();
        if (thumbnail.GetID() != 0)
        {
            renderer.DrawQuad(x, y, kThumbW, kThumbH, thumbnail, Render::Color{ 1.0f, 1.0f, 1.0f, alpha });
        }

        renderer.DrawQuad(x - kThumbBorder, y - kThumbBorder, kThumbW + kThumbBorder * 2.0f, kThumbBorder, black);
        renderer.DrawQuad(x - kThumbBorder, y + kThumbH, kThumbW + kThumbBorder * 2.0f, kThumbBorder, black);
        renderer.DrawQuad(x - kThumbBorder, y, kThumbBorder, kThumbH, black);
        renderer.DrawQuad(x + kThumbW, y, kThumbBorder, kThumbH, black);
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
        drawControl("volControlFulll instance 10000", 456.85f, 626.75f);
        drawControl("companionConnectButton instance 10000", 891.45f, 635.85f);

        bool current = loaded == selected;
        float position = current ? audio.getPosition() : 0.0f;
        float length = current ? audio.getLength() : 0.0f;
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
        if (songs.empty())
        {
            alphabet.drawScrolling(renderer, "No songs found!", kTextX, kTitleBaseline, maxWidth, marqueeTime, kTextScale);
            return;
        }

        const Song& song = songs[static_cast<size_t>(selected)];
        alphabet.drawScrolling(renderer, song.title, kTextX, kTitleBaseline, maxWidth, marqueeTime, kTextScale);
        alphabet.drawScrolling(renderer, song.artist, kTextX, kArtistBaseline, maxWidth, marqueeTime, kTextScale);
    }
}
