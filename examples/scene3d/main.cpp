#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <spdlog/spdlog.h>

#include "free_camera.hpp"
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
    glm::vec3 position;
    glm::vec3 color;
};

struct Mesh {
    std::unique_ptr<syeagine::rhi::Buffer> vertexBuffer;
    std::unique_ptr<syeagine::rhi::Buffer> indexBuffer;
    std::uint32_t indexCount{};
    glm::mat4 model{1.0F};
};

Mesh createMesh(syeagine::rhi::RenderDevice &device, std::span<const Vertex> vertices,
                std::span<const std::uint32_t> indices, const glm::mat4 &model) {
    Mesh mesh;
    mesh.vertexBuffer = device.createBuffer(
        {vertices.size_bytes(), syeagine::rhi::BufferUsage::Vertex}, std::as_bytes(vertices));
    mesh.indexBuffer = device.createBuffer(
        {indices.size_bytes(), syeagine::rhi::BufferUsage::Index}, std::as_bytes(indices));
    mesh.indexCount = static_cast<std::uint32_t>(indices.size());
    mesh.model = model;
    return mesh;
}

Mesh createSphere(syeagine::rhi::RenderDevice &device, const glm::mat4 &model) {
    constexpr std::uint32_t latitudeSegments = 16;
    constexpr std::uint32_t longitudeSegments = 24;
    constexpr float radius = 0.72F;

    std::vector<Vertex> vertices;
    vertices.reserve((latitudeSegments + 1) * (longitudeSegments + 1));
    for (std::uint32_t latitude = 0; latitude <= latitudeSegments; ++latitude) {
        const float phi = std::numbers::pi_v<float> * static_cast<float>(latitude) /
                          static_cast<float>(latitudeSegments);
        for (std::uint32_t longitude = 0; longitude <= longitudeSegments; ++longitude) {
            const float theta = 2.0F * std::numbers::pi_v<float> * static_cast<float>(longitude) /
                                static_cast<float>(longitudeSegments);
            const glm::vec3 direction{std::sin(phi) * std::cos(theta), std::cos(phi),
                                      std::sin(phi) * std::sin(theta)};
            const glm::vec3 color{0.20F + 0.65F * (direction.x * 0.5F + 0.5F),
                                  0.22F + 0.60F * (direction.y * 0.5F + 0.5F), 0.85F};
            vertices.push_back({direction * radius, color});
        }
    }

    std::vector<std::uint32_t> indices;
    indices.reserve(latitudeSegments * longitudeSegments * 6);
    for (std::uint32_t latitude = 0; latitude < latitudeSegments; ++latitude) {
        for (std::uint32_t longitude = 0; longitude < longitudeSegments; ++longitude) {
            const std::uint32_t first = latitude * (longitudeSegments + 1) + longitude;
            const std::uint32_t nextRow = first + longitudeSegments + 1;
            indices.insert(indices.end(),
                           {first, first + 1, nextRow, first + 1, nextRow + 1, nextRow});
        }
    }

    return createMesh(device, vertices, indices, model);
}

void drawMesh(syeagine::rhi::CommandList &commands, const Mesh &mesh, const glm::mat4 &view,
              const glm::mat4 &projection) {
    commands.setUniformMat4("uModel", std::span<const float, 16>(glm::value_ptr(mesh.model), 16));
    commands.setUniformMat4("uView", std::span<const float, 16>(glm::value_ptr(view), 16));
    commands.setUniformMat4("uProjection",
                            std::span<const float, 16>(glm::value_ptr(projection), 16));
    commands.bindVertexBuffer(*mesh.vertexBuffer);
    commands.bindIndexBuffer(*mesh.indexBuffer);
    commands.drawIndexed(mesh.indexCount);
}

} // namespace

int main() {
    spdlog::set_level(spdlog::level::info);
    spdlog::set_pattern("[%T] [%^%l%$] %v");
    spdlog::info("Syeagine 3D scene starting...");
    spdlog::info("WASD: move, mouse: look, Space/Shift: move vertically, Escape: quit");

    try {
        syeagine::platform::GLFWWindow window({"Syeagine - 3D Scene", 1280, 720, true});
        window.setCursorCaptured(true);
        auto device =
            syeagine::rhi::createRenderDevice(syeagine::rhi::GraphicsAPI::OpenGL, &window);

        constexpr std::array<Vertex, 8> cubeVertices{{
            {{-0.75F, -0.75F, -0.75F}, {0.85F, 0.25F, 0.20F}},
            {{0.75F, -0.75F, -0.75F}, {0.95F, 0.55F, 0.20F}},
            {{0.75F, 0.75F, -0.75F}, {0.95F, 0.80F, 0.25F}},
            {{-0.75F, 0.75F, -0.75F}, {0.30F, 0.75F, 0.35F}},
            {{-0.75F, -0.75F, 0.75F}, {0.25F, 0.55F, 0.90F}},
            {{0.75F, -0.75F, 0.75F}, {0.30F, 0.80F, 0.90F}},
            {{0.75F, 0.75F, 0.75F}, {0.70F, 0.40F, 0.90F}},
            {{-0.75F, 0.75F, 0.75F}, {0.90F, 0.35F, 0.65F}},
        }};
        constexpr std::array<std::uint32_t, 36> cubeIndices{
            4, 5, 6, 6, 7, 4, 1, 0, 3, 3, 2, 1, 0, 4, 7, 7, 3, 0,
            5, 1, 2, 2, 6, 5, 3, 7, 6, 6, 2, 3, 0, 1, 5, 5, 4, 0,
        };

        constexpr std::array<Vertex, 4> planeVertices{{
            {{-6.0F, 0.0F, -6.0F}, {0.30F, 0.42F, 0.50F}},
            {{-6.0F, 0.0F, 6.0F}, {0.30F, 0.42F, 0.50F}},
            {{6.0F, 0.0F, 6.0F}, {0.42F, 0.52F, 0.58F}},
            {{6.0F, 0.0F, -6.0F}, {0.42F, 0.52F, 0.58F}},
        }};
        constexpr std::array<std::uint32_t, 6> planeIndices{0, 1, 2, 0, 2, 3};

        constexpr std::array<Vertex, 5> pyramidVertices{{
            {{-0.78F, 0.0F, -0.78F}, {0.95F, 0.40F, 0.15F}},
            {{0.78F, 0.0F, -0.78F}, {0.95F, 0.72F, 0.15F}},
            {{0.78F, 0.0F, 0.78F}, {0.90F, 0.25F, 0.18F}},
            {{-0.78F, 0.0F, 0.78F}, {0.95F, 0.48F, 0.20F}},
            {{0.0F, 1.55F, 0.0F}, {1.0F, 0.90F, 0.35F}},
        }};
        constexpr std::array<std::uint32_t, 18> pyramidIndices{
            0, 2, 3, 0, 1, 2, 3, 2, 4, 2, 1, 4, 1, 0, 4, 0, 3, 4,
        };

        const glm::mat4 cubeModel = glm::translate(glm::mat4(1.0F), glm::vec3(0.0F, 0.82F, 0.0F));
        const glm::mat4 planeModel{1.0F};
        const glm::mat4 sphereModel =
            glm::translate(glm::mat4(1.0F), glm::vec3(-2.15F, 0.73F, 0.0F));
        const glm::mat4 pyramidModel =
            glm::translate(glm::mat4(1.0F), glm::vec3(2.15F, 0.02F, 0.0F));
        Mesh cube = createMesh(*device, cubeVertices, cubeIndices, cubeModel);
        Mesh plane = createMesh(*device, planeVertices, planeIndices, planeModel);
        Mesh sphere = createSphere(*device, sphereModel);
        Mesh pyramid = createMesh(*device, pyramidVertices, pyramidIndices, pyramidModel);

        auto vertexShader = device->createShader(
            {syeagine::rhi::ShaderStage::Vertex,
             readTextFile(std::filesystem::path(SYEAGINE_SHADER_DIR) / "scene3d.vert")});
        auto fragmentShader = device->createShader(
            {syeagine::rhi::ShaderStage::Fragment,
             readTextFile(std::filesystem::path(SYEAGINE_SHADER_DIR) / "scene3d.frag")});

        syeagine::rhi::PipelineDesc pipelineDesc;
        pipelineDesc.vertexStride = sizeof(Vertex);
        pipelineDesc.vertexAttributes = {
            {0, syeagine::rhi::VertexFormat::Float3, offsetof(Vertex, position)},
            {1, syeagine::rhi::VertexFormat::Float3, offsetof(Vertex, color)},
        };
        pipelineDesc.depthTest = true;
        pipelineDesc.backFaceCulling = true;
        auto pipeline = device->createPipeline(pipelineDesc, *vertexShader, *fragmentShader);
        auto commands = device->createCommandList();

        syeagine::examples::FreeCamera camera;
        using Clock = std::chrono::steady_clock;
        auto previousFrame = Clock::now();
        float elapsedSeconds = 0.0F;

        while (!window.shouldClose()) {
            const auto frameStart = Clock::now();
            const float deltaTime =
                std::chrono::duration<float>(frameStart - previousFrame).count();
            previousFrame = frameStart;

            window.pollEvents();
            if (window.isKeyPressed(syeagine::platform::Key::Escape)) {
                window.requestClose();
            }
            camera.update(window, deltaTime);
            elapsedSeconds += deltaTime;

            const auto framebuffer = window.framebufferSize();
            if (framebuffer.width <= 0 || framebuffer.height <= 0) {
                continue;
            }

            const glm::mat4 view = camera.view();
            const glm::mat4 projection = camera.projection(static_cast<float>(framebuffer.width) /
                                                           static_cast<float>(framebuffer.height));
            const glm::mat4 animatedCubeModel =
                glm::rotate(cubeModel, elapsedSeconds * 0.35F, glm::vec3(0.0F, 1.0F, 0.0F));
            cube.model = animatedCubeModel;

            commands->begin();
            commands->clearColor(0.08F, 0.10F, 0.14F);
            commands->clear();
            commands->bindPipeline(*pipeline);
            drawMesh(*commands, plane, view, projection);
            drawMesh(*commands, cube, view, projection);
            drawMesh(*commands, sphere, view, projection);
            drawMesh(*commands, pyramid, view, projection);
            commands->end();
            device->present();
        }
    } catch (const std::exception &error) {
        spdlog::critical("3D scene failed: {}", error.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
