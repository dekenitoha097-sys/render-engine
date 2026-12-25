#include <cstdlib>
#include <exception>

#include <spdlog/spdlog.h>

#include "platform/window/glfw_window.hpp"
#include "rhi/opengl/opengl_context.hpp"

#ifndef SYEAGINE_ENGINE_VERSION
#define SYEAGINE_ENGINE_VERSION "0.1.0"
#endif

int main() {
    spdlog::set_level(spdlog::level::info);
    spdlog::set_pattern("[%T] [%^%l%$] %v");

    spdlog::info("Syeagine starting...");
    spdlog::info("Version: {}", SYEAGINE_ENGINE_VERSION);

    try {
        syeagine::platform::GLFWWindow window({"Syeagine", 1280, 720, true});
        syeagine::rhi::opengl::OpenGLContext context(window);

        while (!window.shouldClose()) {
            window.pollEvents();
            context.clear(0.08F, 0.10F, 0.14F);
            context.drawTriangle();
            context.present();
        }
    } catch (const std::exception &error) {
        spdlog::critical("Application failed: {}", error.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
