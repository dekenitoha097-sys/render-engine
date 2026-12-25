#pragma once

#include <cstdint>
#include <string>

namespace syeagine::platform {

enum class Key { W, A, S, D, Space, LeftShift, Escape };

struct CursorPosition {
    double x{};
    double y{};
};

struct FramebufferSize {
    int width{};
    int height{};
};

struct WindowDesc {
    std::string title{"Syeagine"};
    std::uint32_t width{1280};
    std::uint32_t height{720};
    bool resizable{true};
};

class Window {
  public:
    virtual ~Window() = default;

    [[nodiscard]] virtual bool shouldClose() const = 0;
    [[nodiscard]] virtual void *nativeHandle() const noexcept = 0;
    [[nodiscard]] virtual bool isKeyPressed(Key key) const = 0;
    [[nodiscard]] virtual CursorPosition cursorPosition() const = 0;
    [[nodiscard]] virtual FramebufferSize framebufferSize() const = 0;
    virtual void pollEvents() = 0;
    virtual void setCursorCaptured(bool captured) = 0;
    virtual void requestClose() = 0;
};

} // namespace syeagine::platform
