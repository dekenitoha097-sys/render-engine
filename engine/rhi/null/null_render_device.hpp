#pragma once

#include <memory>

#include "syeagine/rhi/rhi.hpp"

namespace syeagine::rhi::null_backend {

[[nodiscard]] std::unique_ptr<RenderDevice> createNullRenderDevice();

} // namespace syeagine::rhi::null_backend
