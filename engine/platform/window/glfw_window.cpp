#include "platform/window/glfw_window.hpp"

#include <limits>
#include <stdexcept>
#include <string>

#include <GLFW/glfw3.h>
#include <spdlog/spdlog.h>

namespace syeagine::platform {

struct GLFWWindow::Impl {
    explicit Impl(GLFWwindow *nativeWindow) : window(nativeWindow) {}

    GLFWwindow *window;
};

GLFWWindow::GLFWWindow(const WindowDesc &desc) {
    if (desc.width == 0 || desc.height == 0 ||
        desc.width > static_cast<std::uint32_t>(std::numeric_limits<int>::max()) ||
        desc.height > static_cast<std::uint32_t>(std::numeric_limits<int>::max())) {
        throw std::invalid_argument("Window dimensions must be positive and fit in an int");
    }

    glfwSetErrorCallback([](int errorCode, const char *description) {
        spdlog::error("GLFW error {}: {}", errorCode, description);
    });

    if (glfwInit() != GLFW_TRUE) {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
    glfwWindowHint(GLFW_RESIZABLE, desc.resizable ? GLFW_TRUE : GLFW_FALSE);

    GLFWwindow *nativeWindow =
        glfwCreateWindow(static_cast<int>(desc.width), static_cast<int>(desc.height),
                         desc.title.c_str(), nullptr, nullptr);

    if (nativeWindow == nullptr) {
        glfwTerminate();
        throw std::runtime_error("Failed to create the GLFW window");
    }

    impl_ = std::make_unique<Impl>(nativeWindow);

    spdlog::info("Created GLFW window '{}': {}x{}", desc.title, desc.width, desc.height);
}

GLFWWindow::~GLFWWindow() {
    if (impl_ != nullptr) {
        glfwDestroyWindow(impl_->window);
        glfwTerminate();
    }
}

bool GLFWWindow::shouldClose() const {
    return glfwWindowShouldClose(impl_->window) == GLFW_TRUE;
}

void *GLFWWindow::nativeHandle() const noexcept {
    return impl_->window;
}

void GLFWWindow::pollEvents() {
    glfwPollEvents();
}

} // namespace syeagine::platform
