#pragma once

#include <memory>

#include "platform/window/window.hpp"

namespace syeagine::platform {

class GLFWWindow final : public Window {
  public:
    explicit GLFWWindow(const WindowDesc &desc);
    ~GLFWWindow() override;

    GLFWWindow(const GLFWWindow &) = delete;
    GLFWWindow &operator=(const GLFWWindow &) = delete;
    GLFWWindow(GLFWWindow &&) = delete;
    GLFWWindow &operator=(GLFWWindow &&) = delete;

    [[nodiscard]] bool shouldClose() const override;
    [[nodiscard]] void *nativeHandle() const noexcept override;
    [[nodiscard]] bool isKeyPressed(Key key) const override;
    [[nodiscard]] CursorPosition cursorPosition() const override;
    [[nodiscard]] FramebufferSize framebufferSize() const override;
    void pollEvents() override;
    void setCursorCaptured(bool captured) override;
    void requestClose() override;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace syeagine::platform
