#define GLFW_INCLUDE_NONE
#include "rhi/opengl/opengl_render_device.hpp"

#include <GL/glcorearb.h>
#include <GLFW/glfw3.h>
#include <spdlog/spdlog.h>

#include "platform/window/window.hpp"

#include <array>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace syeagine::rhi::opengl {
namespace {

template <typename Function> Function loadOpenGLFunction(const char *name) {
    return reinterpret_cast<Function>(glfwGetProcAddress(name));
}

struct OpenGLFunctions {
    PFNGLCLEARCOLORPROC clearColor{};
    PFNGLCLEARPROC clear{};
    PFNGLGETSTRINGPROC getString{};
    PFNGLCREATESHADERPROC createShader{};
    PFNGLSHADERSOURCEPROC shaderSource{};
    PFNGLCOMPILESHADERPROC compileShader{};
    PFNGLGETSHADERIVPROC getShaderiv{};
    PFNGLGETSHADERINFOLOGPROC getShaderInfoLog{};
    PFNGLDELETESHADERPROC deleteShader{};
    PFNGLCREATEPROGRAMPROC createProgram{};
    PFNGLATTACHSHADERPROC attachShader{};
    PFNGLLINKPROGRAMPROC linkProgram{};
    PFNGLGETPROGRAMIVPROC getProgramiv{};
    PFNGLGETPROGRAMINFOLOGPROC getProgramInfoLog{};
    PFNGLDELETEPROGRAMPROC deleteProgram{};
    PFNGLUSEPROGRAMPROC useProgram{};
    PFNGLGENVERTEXARRAYSPROC genVertexArrays{};
    PFNGLBINDVERTEXARRAYPROC bindVertexArray{};
    PFNGLDELETEVERTEXARRAYSPROC deleteVertexArrays{};
    PFNGLGENBUFFERSPROC genBuffers{};
    PFNGLBINDBUFFERPROC bindBuffer{};
    PFNGLBUFFERDATAPROC bufferData{};
    PFNGLDELETEBUFFERSPROC deleteBuffers{};
    PFNGLVERTEXATTRIBPOINTERPROC vertexAttribPointer{};
    PFNGLENABLEVERTEXATTRIBARRAYPROC enableVertexAttribArray{};
    PFNGLDRAWARRAYSPROC drawArrays{};
    PFNGLDRAWELEMENTSPROC drawElements{};
    PFNGLENABLEPROC enable{};
    PFNGLDISABLEPROC disable{};
    PFNGLDEPTHFUNCPROC depthFunc{};
    PFNGLCULLFACEPROC cullFace{};
    PFNGLFRONTFACEPROC frontFace{};
    PFNGLGETUNIFORMLOCATIONPROC getUniformLocation{};
    PFNGLUNIFORMMATRIX4FVPROC uniformMatrix4fv{};
    PFNGLDEBUGMESSAGECALLBACKPROC debugMessageCallback{};
    PFNGLVIEWPORTPROC viewport{};
    PFNGLGENTEXTURESPROC genTextures{};
    PFNGLBINDTEXTUREPROC bindTexture{};
    PFNGLDELETETEXTURESPROC deleteTextures{};
    PFNGLTEXIMAGE2DPROC texImage2D{};

    bool load() {
#define SYEAGINE_LOAD_GL(member, symbol)                                                           \
    member = loadOpenGLFunction<decltype(member)>(symbol);                                         \
    if (member == nullptr) {                                                                       \
        spdlog::error("Failed to load OpenGL function {}", symbol);                                \
        return false;                                                                              \
    }

        SYEAGINE_LOAD_GL(clearColor, "glClearColor")
        SYEAGINE_LOAD_GL(clear, "glClear")
        SYEAGINE_LOAD_GL(getString, "glGetString")
        SYEAGINE_LOAD_GL(createShader, "glCreateShader")
        SYEAGINE_LOAD_GL(shaderSource, "glShaderSource")
        SYEAGINE_LOAD_GL(compileShader, "glCompileShader")
        SYEAGINE_LOAD_GL(getShaderiv, "glGetShaderiv")
        SYEAGINE_LOAD_GL(getShaderInfoLog, "glGetShaderInfoLog")
        SYEAGINE_LOAD_GL(deleteShader, "glDeleteShader")
        SYEAGINE_LOAD_GL(createProgram, "glCreateProgram")
        SYEAGINE_LOAD_GL(attachShader, "glAttachShader")
        SYEAGINE_LOAD_GL(linkProgram, "glLinkProgram")
        SYEAGINE_LOAD_GL(getProgramiv, "glGetProgramiv")
        SYEAGINE_LOAD_GL(getProgramInfoLog, "glGetProgramInfoLog")
        SYEAGINE_LOAD_GL(deleteProgram, "glDeleteProgram")
        SYEAGINE_LOAD_GL(useProgram, "glUseProgram")
        SYEAGINE_LOAD_GL(genVertexArrays, "glGenVertexArrays")
        SYEAGINE_LOAD_GL(bindVertexArray, "glBindVertexArray")
        SYEAGINE_LOAD_GL(deleteVertexArrays, "glDeleteVertexArrays")
        SYEAGINE_LOAD_GL(genBuffers, "glGenBuffers")
        SYEAGINE_LOAD_GL(bindBuffer, "glBindBuffer")
        SYEAGINE_LOAD_GL(bufferData, "glBufferData")
        SYEAGINE_LOAD_GL(deleteBuffers, "glDeleteBuffers")
        SYEAGINE_LOAD_GL(vertexAttribPointer, "glVertexAttribPointer")
        SYEAGINE_LOAD_GL(enableVertexAttribArray, "glEnableVertexAttribArray")
        SYEAGINE_LOAD_GL(drawArrays, "glDrawArrays")
        SYEAGINE_LOAD_GL(drawElements, "glDrawElements")
        SYEAGINE_LOAD_GL(enable, "glEnable")
        SYEAGINE_LOAD_GL(disable, "glDisable")
        SYEAGINE_LOAD_GL(depthFunc, "glDepthFunc")
        SYEAGINE_LOAD_GL(cullFace, "glCullFace")
        SYEAGINE_LOAD_GL(frontFace, "glFrontFace")
        SYEAGINE_LOAD_GL(getUniformLocation, "glGetUniformLocation")
        SYEAGINE_LOAD_GL(uniformMatrix4fv, "glUniformMatrix4fv")
        SYEAGINE_LOAD_GL(debugMessageCallback, "glDebugMessageCallback")
        SYEAGINE_LOAD_GL(viewport, "glViewport")
        SYEAGINE_LOAD_GL(genTextures, "glGenTextures")
        SYEAGINE_LOAD_GL(bindTexture, "glBindTexture")
        SYEAGINE_LOAD_GL(deleteTextures, "glDeleteTextures")
        SYEAGINE_LOAD_GL(texImage2D, "glTexImage2D")

#undef SYEAGINE_LOAD_GL
        return true;
    }
};

void APIENTRY openGLDebugMessage(GLenum, GLenum type, GLuint id, GLenum severity, GLsizei,
                                 const GLchar *message, const void *) {
    if (type == GL_DEBUG_TYPE_ERROR || severity == GL_DEBUG_SEVERITY_HIGH) {
        spdlog::error("OpenGL debug message {}: {}", id, message);
    } else if (severity != GL_DEBUG_SEVERITY_NOTIFICATION) {
        spdlog::warn("OpenGL debug message {}: {}", id, message);
    }
}

GLenum bufferTarget(BufferUsage usage) {
    switch (usage) {
    case BufferUsage::Vertex:
        return GL_ARRAY_BUFFER;
    case BufferUsage::Index:
        // The index buffer is attached to a VAO later during command recording.
        return GL_COPY_WRITE_BUFFER;
    case BufferUsage::Uniform:
        return GL_UNIFORM_BUFFER;
    }
    throw std::invalid_argument("Unsupported OpenGL buffer usage");
}

GLenum shaderType(ShaderStage stage) {
    switch (stage) {
    case ShaderStage::Vertex:
        return GL_VERTEX_SHADER;
    case ShaderStage::Fragment:
        return GL_FRAGMENT_SHADER;
    }
    throw std::invalid_argument("Unsupported OpenGL shader stage");
}

GLint vertexComponentCount(VertexFormat format) {
    switch (format) {
    case VertexFormat::Float2:
        return 2;
    case VertexFormat::Float3:
        return 3;
    }
    throw std::invalid_argument("Unsupported OpenGL vertex format");
}

class OpenGLBuffer final : public Buffer {
  public:
    OpenGLBuffer(OpenGLFunctions &gl, const BufferDesc &desc,
                 std::span<const std::byte> initialData)
        : gl_(gl), usage_(desc.usage) {
        if (desc.size == 0 || initialData.size() > desc.size ||
            desc.size > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max())) {
            throw std::invalid_argument("Invalid OpenGL buffer size or initial data");
        }

        gl_.genBuffers(1, &id_);
        gl_.bindBuffer(bufferTarget(usage_), id_);
        gl_.bufferData(bufferTarget(usage_), static_cast<GLsizeiptr>(desc.size),
                       initialData.empty() ? nullptr : initialData.data(), GL_STATIC_DRAW);
    }

    ~OpenGLBuffer() override {
        if (id_ != 0) {
            gl_.deleteBuffers(1, &id_);
        }
    }

    [[nodiscard]] GLuint id() const noexcept {
        return id_;
    }
    [[nodiscard]] BufferUsage usage() const noexcept {
        return usage_;
    }

  private:
    OpenGLFunctions &gl_;
    BufferUsage usage_;
    GLuint id_{};
};

class OpenGLTexture final : public Texture {
  public:
    OpenGLTexture(OpenGLFunctions &gl, const TextureDesc &desc) : gl_(gl) {
        if (desc.width == 0 || desc.height == 0 ||
            desc.width > static_cast<std::uint32_t>(std::numeric_limits<GLsizei>::max()) ||
            desc.height > static_cast<std::uint32_t>(std::numeric_limits<GLsizei>::max())) {
            throw std::invalid_argument("Invalid OpenGL texture dimensions");
        }

        const GLenum internalFormat =
            desc.format == TextureFormat::RGBA8 ? GL_RGBA8 : GL_DEPTH_COMPONENT24;
        const GLenum format = desc.format == TextureFormat::RGBA8 ? GL_RGBA : GL_DEPTH_COMPONENT;
        const GLenum type =
            desc.format == TextureFormat::RGBA8 ? GL_UNSIGNED_BYTE : GL_UNSIGNED_INT;

        gl_.genTextures(1, &id_);
        gl_.bindTexture(GL_TEXTURE_2D, id_);
        gl_.texImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(internalFormat),
                       static_cast<GLsizei>(desc.width), static_cast<GLsizei>(desc.height), 0,
                       format, type, nullptr);
    }

    ~OpenGLTexture() override {
        if (id_ != 0) {
            gl_.deleteTextures(1, &id_);
        }
    }

  private:
    OpenGLFunctions &gl_;
    GLuint id_{};
};

class OpenGLShader final : public Shader {
  public:
    OpenGLShader(OpenGLFunctions &gl, const ShaderDesc &desc) : gl_(gl), stage_(desc.stage) {
        if (desc.source.empty()) {
            throw std::invalid_argument("OpenGL shader source cannot be empty");
        }

        id_ = gl_.createShader(shaderType(stage_));
        const GLchar *source = desc.source.c_str();
        gl_.shaderSource(id_, 1, &source, nullptr);
        gl_.compileShader(id_);

        GLint compiled = GL_FALSE;
        gl_.getShaderiv(id_, GL_COMPILE_STATUS, &compiled);
        if (compiled != GL_TRUE) {
            std::array<GLchar, 2048> log{};
            gl_.getShaderInfoLog(id_, static_cast<GLsizei>(log.size()), nullptr, log.data());
            gl_.deleteShader(id_);
            id_ = 0;
            throw std::runtime_error(std::string("OpenGL shader compilation failed: ") +
                                     log.data());
        }
    }

    ~OpenGLShader() override {
        if (id_ != 0) {
            gl_.deleteShader(id_);
        }
    }

    [[nodiscard]] ShaderStage stage() const noexcept override {
        return stage_;
    }
    [[nodiscard]] GLuint id() const noexcept {
        return id_;
    }

  private:
    OpenGLFunctions &gl_;
    ShaderStage stage_;
    GLuint id_{};
};

class OpenGLPipeline final : public Pipeline {
  public:
    OpenGLPipeline(OpenGLFunctions &gl, const PipelineDesc &desc, const Shader &vertexShader,
                   const Shader &fragmentShader)
        : gl_(gl), desc_(desc) {
        const auto *vertex = dynamic_cast<const OpenGLShader *>(&vertexShader);
        const auto *fragment = dynamic_cast<const OpenGLShader *>(&fragmentShader);
        if (vertex == nullptr || fragment == nullptr || vertex->stage() != ShaderStage::Vertex ||
            fragment->stage() != ShaderStage::Fragment) {
            throw std::invalid_argument("OpenGL pipeline requires a vertex and fragment shader");
        }
        if (desc_.vertexStride == 0 || desc_.vertexAttributes.empty() ||
            desc_.vertexStride > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())) {
            throw std::invalid_argument("Invalid OpenGL pipeline vertex layout");
        }

        program_ = gl_.createProgram();
        gl_.attachShader(program_, vertex->id());
        gl_.attachShader(program_, fragment->id());
        gl_.linkProgram(program_);

        GLint linked = GL_FALSE;
        gl_.getProgramiv(program_, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE) {
            std::array<GLchar, 2048> log{};
            gl_.getProgramInfoLog(program_, static_cast<GLsizei>(log.size()), nullptr, log.data());
            gl_.deleteProgram(program_);
            program_ = 0;
            throw std::runtime_error(std::string("OpenGL pipeline link failed: ") + log.data());
        }

        gl_.genVertexArrays(1, &vertexArray_);
    }

    ~OpenGLPipeline() override {
        if (vertexArray_ != 0) {
            gl_.deleteVertexArrays(1, &vertexArray_);
        }
        if (program_ != 0) {
            gl_.deleteProgram(program_);
        }
    }

    [[nodiscard]] GLuint program() const noexcept {
        return program_;
    }
    [[nodiscard]] GLuint vertexArray() const noexcept {
        return vertexArray_;
    }
    [[nodiscard]] const PipelineDesc &desc() const noexcept {
        return desc_;
    }

  private:
    OpenGLFunctions &gl_;
    PipelineDesc desc_;
    GLuint program_{};
    GLuint vertexArray_{};
};

class OpenGLCommandList final : public CommandList {
  public:
    OpenGLCommandList(OpenGLFunctions &gl, GLFWwindow *window) : gl_(gl), window_(window) {}

    void begin() override {
        if (recording_) {
            throw std::logic_error("OpenGL command list is already recording");
        }
        recording_ = true;
        pipeline_ = nullptr;
        vertexBufferBound_ = false;
        indexBufferBound_ = false;
    }

    void clearColor(float red, float green, float blue, float alpha) override {
        requireRecording();
        gl_.clearColor(red, green, blue, alpha);
    }

    void clear() override {
        requireRecording();
        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window_, &width, &height);
        gl_.viewport(0, 0, width, height);
        gl_.clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }

    void bindPipeline(const Pipeline &pipeline) override {
        requireRecording();
        pipeline_ = dynamic_cast<const OpenGLPipeline *>(&pipeline);
        if (pipeline_ == nullptr) {
            throw std::invalid_argument("Pipeline belongs to a different render backend");
        }
        gl_.useProgram(pipeline_->program());
        gl_.bindVertexArray(pipeline_->vertexArray());
        if (pipeline_->desc().depthTest) {
            gl_.enable(GL_DEPTH_TEST);
            gl_.depthFunc(GL_LESS);
        } else {
            gl_.disable(GL_DEPTH_TEST);
        }
        if (pipeline_->desc().backFaceCulling) {
            gl_.enable(GL_CULL_FACE);
            gl_.cullFace(GL_BACK);
            gl_.frontFace(GL_CCW);
        } else {
            gl_.disable(GL_CULL_FACE);
        }
    }

    void bindVertexBuffer(const Buffer &buffer) override {
        requireRecording();
        if (pipeline_ == nullptr) {
            throw std::logic_error("Bind a pipeline before its vertex buffer");
        }
        const auto *vertexBuffer = dynamic_cast<const OpenGLBuffer *>(&buffer);
        if (vertexBuffer == nullptr || vertexBuffer->usage() != BufferUsage::Vertex) {
            throw std::invalid_argument("Expected an OpenGL vertex buffer");
        }

        gl_.bindBuffer(GL_ARRAY_BUFFER, vertexBuffer->id());
        for (const auto &attribute : pipeline_->desc().vertexAttributes) {
            gl_.vertexAttribPointer(attribute.location, vertexComponentCount(attribute.format),
                                    GL_FLOAT, GL_FALSE,
                                    static_cast<GLsizei>(pipeline_->desc().vertexStride),
                                    reinterpret_cast<const void *>(attribute.offset));
            gl_.enableVertexAttribArray(attribute.location);
        }
        vertexBufferBound_ = true;
    }

    void bindIndexBuffer(const Buffer &buffer) override {
        requireRecording();
        if (pipeline_ == nullptr) {
            throw std::logic_error("Bind a pipeline before its index buffer");
        }
        const auto *indexBuffer = dynamic_cast<const OpenGLBuffer *>(&buffer);
        if (indexBuffer == nullptr || indexBuffer->usage() != BufferUsage::Index) {
            throw std::invalid_argument("Expected an OpenGL index buffer");
        }
        gl_.bindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer->id());
        indexBufferBound_ = true;
    }

    void setUniformMat4(std::string_view name, std::span<const float, 16> values) override {
        requireRecording();
        if (pipeline_ == nullptr) {
            throw std::logic_error("Bind a pipeline before setting its uniforms");
        }
        const std::string uniformName(name);
        const GLint location = gl_.getUniformLocation(pipeline_->program(), uniformName.c_str());
        if (location >= 0) {
            gl_.uniformMatrix4fv(location, 1, GL_FALSE, values.data());
        }
    }

    void draw(std::uint32_t vertexCount, std::uint32_t firstVertex) override {
        requireRecording();
        if (pipeline_ == nullptr || !vertexBufferBound_ || vertexCount == 0 ||
            vertexCount > static_cast<std::uint32_t>(std::numeric_limits<GLsizei>::max()) ||
            firstVertex > static_cast<std::uint32_t>(std::numeric_limits<GLint>::max())) {
            throw std::logic_error("OpenGL draw requires a pipeline, vertex buffer, and vertices");
        }
        gl_.drawArrays(GL_TRIANGLES, static_cast<GLint>(firstVertex),
                       static_cast<GLsizei>(vertexCount));
    }

    void drawIndexed(std::uint32_t indexCount, std::uint32_t firstIndex) override {
        requireRecording();
        if (pipeline_ == nullptr || !vertexBufferBound_ || !indexBufferBound_ || indexCount == 0 ||
            indexCount > static_cast<std::uint32_t>(std::numeric_limits<GLsizei>::max())) {
            throw std::logic_error("OpenGL indexed draw requires a pipeline, vertex buffer, index "
                                   "buffer, and indices");
        }
        const auto byteOffset = static_cast<std::uintptr_t>(firstIndex) * sizeof(std::uint32_t);
        gl_.drawElements(GL_TRIANGLES, static_cast<GLsizei>(indexCount), GL_UNSIGNED_INT,
                         reinterpret_cast<const void *>(byteOffset));
    }

    void end() override {
        requireRecording();
        recording_ = false;
    }

  private:
    void requireRecording() const {
        if (!recording_) {
            throw std::logic_error("OpenGL command list is not recording");
        }
    }

    OpenGLFunctions &gl_;
    GLFWwindow *window_;
    const OpenGLPipeline *pipeline_{};
    bool recording_{};
    bool vertexBufferBound_{};
    bool indexBufferBound_{};
};

class OpenGLRenderDevice final : public RenderDevice {
  public:
    explicit OpenGLRenderDevice(platform::Window &window)
        : window_(static_cast<GLFWwindow *>(window.nativeHandle())) {
        if (window_ == nullptr) {
            throw std::invalid_argument("OpenGL render device requires a valid GLFW window");
        }

        glfwMakeContextCurrent(window_);
        glfwSwapInterval(1);
        if (!gl_.load()) {
            glfwMakeContextCurrent(nullptr);
            throw std::runtime_error("Failed to load required OpenGL functions");
        }

        const auto *version = gl_.getString(GL_VERSION);
        if (version == nullptr) {
            glfwMakeContextCurrent(nullptr);
            throw std::runtime_error("OpenGL context did not report its version");
        }
        spdlog::info("OpenGL render device ready (version {})",
                     reinterpret_cast<const char *>(version));

        gl_.enable(GL_DEBUG_OUTPUT);
        gl_.enable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        gl_.debugMessageCallback(openGLDebugMessage, nullptr);
    }

    ~OpenGLRenderDevice() override {
        glfwMakeContextCurrent(nullptr);
    }

    [[nodiscard]] GraphicsAPI api() const noexcept override {
        return GraphicsAPI::OpenGL;
    }

    [[nodiscard]] std::unique_ptr<Buffer>
    createBuffer(const BufferDesc &desc, std::span<const std::byte> initialData) override {
        return std::make_unique<OpenGLBuffer>(gl_, desc, initialData);
    }

    [[nodiscard]] std::unique_ptr<Texture> createTexture(const TextureDesc &desc) override {
        return std::make_unique<OpenGLTexture>(gl_, desc);
    }

    [[nodiscard]] std::unique_ptr<Shader> createShader(const ShaderDesc &desc) override {
        return std::make_unique<OpenGLShader>(gl_, desc);
    }

    [[nodiscard]] std::unique_ptr<Pipeline> createPipeline(const PipelineDesc &desc,
                                                           const Shader &vertexShader,
                                                           const Shader &fragmentShader) override {
        return std::make_unique<OpenGLPipeline>(gl_, desc, vertexShader, fragmentShader);
    }

    [[nodiscard]] std::unique_ptr<CommandList> createCommandList() override {
        return std::make_unique<OpenGLCommandList>(gl_, window_);
    }

    void present() override {
        glfwSwapBuffers(window_);
    }

  private:
    GLFWwindow *window_;
    OpenGLFunctions gl_;
};

} // namespace

std::unique_ptr<RenderDevice> createOpenGLRenderDevice(platform::Window &window) {
    return std::make_unique<OpenGLRenderDevice>(window);
}

} // namespace syeagine::rhi::opengl
