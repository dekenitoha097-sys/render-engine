#include "syeagine/rhi/rhi.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>

int main() {
    try {
        auto device = syeagine::rhi::createRenderDevice(syeagine::rhi::GraphicsAPI::Null);
        if (device->api() != syeagine::rhi::GraphicsAPI::Null) {
            std::cerr << "Factory did not select the Null backend\n";
            return 1;
        }

        try {
            (void)syeagine::rhi::createRenderDevice(syeagine::rhi::GraphicsAPI::OpenGL);
            std::cerr << "OpenGL factory accepted a missing window\n";
            return 1;
        } catch (const std::invalid_argument &) {
            // An OpenGL device needs a window to own its context.
        }
    } catch (const std::exception &error) {
        std::cerr << "RHI factory test failed: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
