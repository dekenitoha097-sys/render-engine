#include <array>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <span>
#include <stdexcept>
#include <string>

#include <spdlog/spdlog.h>

#include "platform/window/glfw_window.hpp"
#include "syeagine/rhi/rhi.hpp"

#ifndef SYEAGINE_ENGINE_VERSION
#define SYEAGINE_ENGINE_VERSION "0.1.0"
#endif

namespace {

std::string readTextFile(const std::filesystem::path &path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Failed to open shader file: " + path.string());
    }
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

struct Vertex {
    float position[2];
    float color[3];
};

} // namespace

int main() {
    spdlog::set_level(spdlog::level::info);
    spdlog::set_pattern("[%T] [%^%l%$] %v");

    spdlog::info("Syeagine triangle example starting...");
    spdlog::info("Version: {}", SYEAGINE_ENGINE_VERSION);

    try {
        syeagine::platform::GLFWWindow window({"Syeagine - Triangle", 1280, 720, true});
        using namespace syeagine::rhi;

        auto device = createRenderDevice(GraphicsAPI::OpenGL, &window);

        constexpr std::array<Vertex, 3> vertices{{
            {{-0.65F, -0.55F}, {1.0F, 0.2F, 0.2F}},
            {{0.65F, -0.55F}, {0.2F, 1.0F, 0.3F}},
            {{0.0F, 0.65F}, {0.2F, 0.4F, 1.0F}},
        }};
        const BufferDesc vertexBufferDesc{sizeof(vertices), BufferUsage::Vertex};
        auto vertexBuffer =
            device->createBuffer(vertexBufferDesc, std::as_bytes(std::span(vertices)));

        auto vertexShader = device->createShader(
            {ShaderStage::Vertex,
             readTextFile(std::filesystem::path(SYEAGINE_SHADER_DIR) / "triangle.vert")});
        auto fragmentShader = device->createShader(
            {ShaderStage::Fragment,
             readTextFile(std::filesystem::path(SYEAGINE_SHADER_DIR) / "triangle.frag")});

        PipelineDesc pipelineDesc;
        pipelineDesc.vertexStride = sizeof(Vertex);
        pipelineDesc.vertexAttributes = {
            {0, VertexFormat::Float2, offsetof(Vertex, position)},
            {1, VertexFormat::Float3, offsetof(Vertex, color)},
        };
        auto pipeline = device->createPipeline(pipelineDesc, *vertexShader, *fragmentShader);
        auto commands = device->createCommandList();

        while (!window.shouldClose()) {
            window.pollEvents();
            commands->begin();
            commands->clearColor(0.08F, 0.10F, 0.14F);
            commands->clear();
            commands->bindPipeline(*pipeline);
            commands->bindVertexBuffer(*vertexBuffer);
            commands->draw(static_cast<std::uint32_t>(vertices.size()));
            commands->end();
            device->present();
        }
    } catch (const std::exception &error) {
        spdlog::critical("Application failed: {}", error.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
