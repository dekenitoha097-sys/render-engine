#include "rhi/opengl/opengl_context.hpp"

#include <stdexcept>

#include <GLFW/glfw3.h>
#include <spdlog/spdlog.h>

namespace aster::rhi::opengl {
namespace {

using ClearColorFunction = void (*)(float, float, float, float);
using ClearFunction = void (*)(unsigned int);
using GetStringFunction = const unsigned char *(*)(unsigned int);

constexpr unsigned int ColorBufferBit = 0x00004000;
constexpr unsigned int VersionName = 0x1F02;

template <typename Function> Function loadOpenGLFunction(const char *name) {
    return reinterpret_cast<Function>(glfwGetProcAddress(name));
}

} // namespace

struct OpenGLContext::Impl {
    GLFWwindow *window;
    ClearColorFunction clearColor;
    ClearFunction clear;
    GetStringFunction getString;
};

OpenGLContext::OpenGLContext(platform::Window &window) {
    auto *nativeWindow = static_cast<GLFWwindow *>(window.nativeHandle());
    if (nativeWindow == nullptr) {
        throw std::invalid_argument("OpenGLContext requires a valid GLFW window");
    }

    glfwMakeContextCurrent(nativeWindow);
    glfwSwapInterval(1);

    auto clearColor = loadOpenGLFunction<ClearColorFunction>("glClearColor");
    auto clear = loadOpenGLFunction<ClearFunction>("glClear");
    auto getString = loadOpenGLFunction<GetStringFunction>("glGetString");
    if (clearColor == nullptr || clear == nullptr || getString == nullptr) {
        glfwMakeContextCurrent(nullptr);
        throw std::runtime_error("Failed to load required OpenGL functions");
    }

    impl_ = std::make_unique<Impl>(Impl{nativeWindow, clearColor, clear, getString});

    const auto *version = impl_->getString(VersionName);
    if (version == nullptr) {
        glfwMakeContextCurrent(nullptr);
        throw std::runtime_error("OpenGL context did not report its version");
    }

    spdlog::info("OpenGL context ready (version {})", reinterpret_cast<const char *>(version));
}

OpenGLContext::~OpenGLContext() {
    if (impl_ != nullptr) {
        glfwMakeContextCurrent(nullptr);
    }
}

void OpenGLContext::clear(float red, float green, float blue, float alpha) {
    impl_->clearColor(red, green, blue, alpha);
    impl_->clear(ColorBufferBit);
}

void OpenGLContext::present() {
    glfwSwapBuffers(impl_->window);
}

} // namespace aster::rhi::opengl
