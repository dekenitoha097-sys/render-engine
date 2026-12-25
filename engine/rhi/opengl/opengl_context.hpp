#pragma once

#include <memory>

#include "platform/window/window.hpp"

namespace syeagine::rhi::opengl {

class OpenGLContext final {
  public:
    explicit OpenGLContext(platform::Window &window);
    ~OpenGLContext();

    OpenGLContext(const OpenGLContext &) = delete;
    OpenGLContext &operator=(const OpenGLContext &) = delete;
    OpenGLContext(OpenGLContext &&) = delete;
    OpenGLContext &operator=(OpenGLContext &&) = delete;

    void clear(float red, float green, float blue, float alpha = 1.0F);
    void drawTriangle();
    void present();

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace syeagine::rhi::opengl
