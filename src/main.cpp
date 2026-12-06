/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#include "mp/cyPlayer.h"

#include <GLFW/glfw3.h>

#include <filesystem>

int main(int argc, char** argv)
{
    mp::cyPlayer game(argc > 0 ? std::filesystem::absolute(argv[0]).parent_path() : std::filesystem::current_path());

    double lastTime = glfwGetTime();

    while (!game.renderer.ShouldClose())
    {
        game.renderer.PollEvents();
        game.events.Update();

        double currentTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentTime - lastTime);
        lastTime = currentTime;

        game.renderer.BeginFrame(Render::Color{ 0.83f, 0.83f, 0.83f, 1.0f }, game.camera.GetX(), game.camera.GetY(), game.camera.GetZoom());
        game.update(deltaTime);
        game.renderer.EndFrame();
    }

    game.renderer.Shutdown();
    return 0;
}
