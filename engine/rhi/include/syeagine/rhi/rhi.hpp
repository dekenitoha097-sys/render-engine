#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace syeagine::platform {
class Window;
}

namespace syeagine::rhi {

enum class GraphicsAPI { OpenGL, Null };
enum class BufferUsage { Vertex, Index, Uniform };
enum class TextureFormat { RGBA8, Depth24 };
enum class ShaderStage { Vertex, Fragment };
enum class VertexFormat { Float2, Float3 };
enum class PrimitiveTopology { Triangles };

struct BufferDesc {
    std::size_t size{};
    BufferUsage usage{BufferUsage::Vertex};
};

struct TextureDesc {
    std::uint32_t width{};
    std::uint32_t height{};
    TextureFormat format{TextureFormat::RGBA8};
};

struct ShaderDesc {
    ShaderStage stage{ShaderStage::Vertex};
    std::string source;
};

struct VertexAttributeDesc {
    std::uint32_t location{};
    VertexFormat format{VertexFormat::Float3};
    std::size_t offset{};
};

struct PipelineDesc {
    std::size_t vertexStride{};
    std::vector<VertexAttributeDesc> vertexAttributes;
    PrimitiveTopology topology{PrimitiveTopology::Triangles};
    bool depthTest{};
    bool backFaceCulling{};
};

class Buffer {
  public:
    virtual ~Buffer() = default;
};

class Texture {
  public:
    virtual ~Texture() = default;
};

class Shader {
  public:
    virtual ~Shader() = default;
    [[nodiscard]] virtual ShaderStage stage() const noexcept = 0;
};

class Pipeline {
  public:
    virtual ~Pipeline() = default;
};

class CommandList {
  public:
    virtual ~CommandList() = default;

    virtual void begin() = 0;
    virtual void clearColor(float red, float green, float blue, float alpha = 1.0F) = 0;
    virtual void clear() = 0;
    virtual void bindPipeline(const Pipeline &pipeline) = 0;
    virtual void bindVertexBuffer(const Buffer &buffer) = 0;
    virtual void bindIndexBuffer(const Buffer &buffer) = 0;
    virtual void setUniformMat4(std::string_view name, std::span<const float, 16> values) = 0;
    virtual void draw(std::uint32_t vertexCount, std::uint32_t firstVertex = 0) = 0;
    virtual void drawIndexed(std::uint32_t indexCount, std::uint32_t firstIndex = 0) = 0;
    virtual void end() = 0;
};

class RenderDevice {
  public:
    virtual ~RenderDevice() = default;

    [[nodiscard]] virtual GraphicsAPI api() const noexcept = 0;
    [[nodiscard]] virtual std::unique_ptr<Buffer>
    createBuffer(const BufferDesc &desc, std::span<const std::byte> initialData = {}) = 0;
    [[nodiscard]] virtual std::unique_ptr<Texture> createTexture(const TextureDesc &desc) = 0;
    [[nodiscard]] virtual std::unique_ptr<Shader> createShader(const ShaderDesc &desc) = 0;
    [[nodiscard]] virtual std::unique_ptr<Pipeline>
    createPipeline(const PipelineDesc &desc, const Shader &vertexShader,
                   const Shader &fragmentShader) = 0;
    [[nodiscard]] virtual std::unique_ptr<CommandList> createCommandList() = 0;
    virtual void present() = 0;
};

[[nodiscard]] std::unique_ptr<RenderDevice> createRenderDevice(GraphicsAPI api,
                                                               platform::Window *window = nullptr);

} // namespace syeagine::rhi
