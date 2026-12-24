#include <cstdlib>
#include <exception>

#include <spdlog/spdlog.h>

#include "platform/window/glfw_window.hpp"

#ifndef ASTER_ENGINE_VERSION
#define ASTER_ENGINE_VERSION "0.1.0"
#endif

int main() {
    spdlog::set_level(spdlog::level::info);
    spdlog::set_pattern("[%T] [%^%l%$] %v");

    spdlog::info("Aster Engine starting...");
    spdlog::info("Version: {}", ASTER_ENGINE_VERSION);

    try {
        aster::platform::GLFWWindow window({"Aster Engine", 1280, 720, true});

        while (!window.shouldClose()) {
            window.pollEvents();
            window.swapBuffers();
        }
    } catch (const std::exception &error) {
        spdlog::critical("Application failed: {}", error.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
