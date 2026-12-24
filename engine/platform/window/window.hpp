#pragma once

#include <cstdint>
#include <string>

namespace aster::platform {

struct WindowDesc {
    std::string title{"Aster Engine"};
    std::uint32_t width{1280};
    std::uint32_t height{720};
    bool resizable{true};
};

class Window {
  public:
    virtual ~Window() = default;

    [[nodiscard]] virtual bool shouldClose() const = 0;
    [[nodiscard]] virtual void *nativeHandle() const noexcept = 0;
    virtual void pollEvents() = 0;
};

} // namespace aster::platform
