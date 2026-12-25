#pragma once

#include <memory>

#include "syeagine/rhi/rhi.hpp"

namespace syeagine::rhi::opengl {

[[nodiscard]] std::unique_ptr<RenderDevice> createOpenGLRenderDevice(platform::Window &window);

} // namespace syeagine::rhi::opengl
