#include <cstdlib>
#include <exception>

#include <spdlog/spdlog.h>

#include "platform/window/glfw_window.hpp"
#include "rhi/opengl/opengl_context.hpp"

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
        aster::rhi::opengl::OpenGLContext context(window);

        while (!window.shouldClose()) {
            window.pollEvents();
            context.clear(0.08F, 0.10F, 0.14F);
            context.present();
        }
    } catch (const std::exception &error) {
        spdlog::critical("Application failed: {}", error.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
