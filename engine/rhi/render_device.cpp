#include "syeagine/rhi/rhi.hpp"

#include <stdexcept>

#include "rhi/null/null_render_device.hpp"
#include "rhi/opengl/opengl_render_device.hpp"

namespace syeagine::rhi {

std::unique_ptr<RenderDevice> createRenderDevice(GraphicsAPI api, platform::Window *window) {
    switch (api) {
    case GraphicsAPI::OpenGL:
        if (window == nullptr) {
            throw std::invalid_argument("OpenGL render device requires a platform window");
        }
        return opengl::createOpenGLRenderDevice(*window);
    case GraphicsAPI::Null:
        return null_backend::createNullRenderDevice();
    }

    throw std::invalid_argument("Unsupported graphics API");
}

} // namespace syeagine::rhi
