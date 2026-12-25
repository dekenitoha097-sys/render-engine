#include "rhi/null/null_render_device.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <vector>

namespace syeagine::rhi::null_backend {
namespace {

class NullBuffer final : public Buffer {
  public:
    NullBuffer(const BufferDesc &desc, std::span<const std::byte> initialData) : bytes_(desc.size) {
        if (desc.size == 0 || initialData.size() > desc.size) {
            throw std::invalid_argument("Invalid Null buffer size or initial data");
        }
        std::copy(initialData.begin(), initialData.end(), bytes_.begin());
    }

  private:
    std::vector<std::byte> bytes_;
};

class NullTexture final : public Texture {
  public:
    explicit NullTexture(const TextureDesc &desc) {
        if (desc.width == 0 || desc.height == 0) {
            throw std::invalid_argument("Null texture dimensions must be positive");
        }
    }
};

class NullShader final : public Shader {
  public:
    explicit NullShader(const ShaderDesc &desc) : stage_(desc.stage) {
        if (desc.source.empty()) {
            throw std::invalid_argument("Null shader source cannot be empty");
        }
    }

    [[nodiscard]] ShaderStage stage() const noexcept override {
        return stage_;
    }

  private:
    ShaderStage stage_;
};

class NullPipeline final : public Pipeline {
  public:
    NullPipeline(const PipelineDesc &desc, const Shader &vertexShader,
                 const Shader &fragmentShader) {
        if (desc.vertexStride == 0 || desc.vertexAttributes.empty() ||
            vertexShader.stage() != ShaderStage::Vertex ||
            fragmentShader.stage() != ShaderStage::Fragment) {
            throw std::invalid_argument("Invalid Null pipeline description");
        }
    }
};

class NullCommandList final : public CommandList {
  public:
    void begin() override {
        if (recording_) {
            throw std::logic_error("Null command list is already recording");
        }
        recording_ = true;
        pipelineBound_ = false;
        vertexBufferBound_ = false;
        indexBufferBound_ = false;
    }

    void clearColor(float, float, float, float) override {
        requireRecording();
    }

    void clear() override {
        requireRecording();
    }

    void bindPipeline(const Pipeline &) override {
        requireRecording();
        pipelineBound_ = true;
    }

    void bindVertexBuffer(const Buffer &) override {
        requireRecording();
        vertexBufferBound_ = true;
    }

    void bindIndexBuffer(const Buffer &) override {
        requireRecording();
        indexBufferBound_ = true;
    }

    void setUniformMat4(std::string_view, std::span<const float, 16>) override {
        requireRecording();
        if (!pipelineBound_) {
            throw std::logic_error("Bind a pipeline before setting its uniforms");
        }
    }

    void draw(std::uint32_t vertexCount, std::uint32_t) override {
        requireRecording();
        if (!pipelineBound_ || !vertexBufferBound_ || vertexCount == 0) {
            throw std::logic_error("Null draw requires a pipeline, vertex buffer, and vertices");
        }
    }

    void drawIndexed(std::uint32_t indexCount, std::uint32_t) override {
        requireRecording();
        if (!pipelineBound_ || !vertexBufferBound_ || !indexBufferBound_ || indexCount == 0) {
            throw std::logic_error(
                "Null indexed draw requires a pipeline, vertex buffer, index buffer, and indices");
        }
    }

    void end() override {
        requireRecording();
        recording_ = false;
    }

  private:
    void requireRecording() const {
        if (!recording_) {
            throw std::logic_error("Null command list is not recording");
        }
    }

    bool recording_{};
    bool pipelineBound_{};
    bool vertexBufferBound_{};
    bool indexBufferBound_{};
};

class NullRenderDevice final : public RenderDevice {
  public:
    [[nodiscard]] GraphicsAPI api() const noexcept override {
        return GraphicsAPI::Null;
    }

    [[nodiscard]] std::unique_ptr<Buffer>
    createBuffer(const BufferDesc &desc, std::span<const std::byte> initialData) override {
        return std::make_unique<NullBuffer>(desc, initialData);
    }

    [[nodiscard]] std::unique_ptr<Texture> createTexture(const TextureDesc &desc) override {
        return std::make_unique<NullTexture>(desc);
    }

    [[nodiscard]] std::unique_ptr<Shader> createShader(const ShaderDesc &desc) override {
        return std::make_unique<NullShader>(desc);
    }

    [[nodiscard]] std::unique_ptr<Pipeline> createPipeline(const PipelineDesc &desc,
                                                           const Shader &vertexShader,
                                                           const Shader &fragmentShader) override {
        return std::make_unique<NullPipeline>(desc, vertexShader, fragmentShader);
    }

    [[nodiscard]] std::unique_ptr<CommandList> createCommandList() override {
        return std::make_unique<NullCommandList>();
    }

    void present() override {}
};

} // namespace

std::unique_ptr<RenderDevice> createNullRenderDevice() {
    return std::make_unique<NullRenderDevice>();
}

} // namespace syeagine::rhi::null_backend
