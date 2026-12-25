#define GLFW_INCLUDE_NONE
#include "rhi/opengl/opengl_context.hpp"

#include <GL/glcorearb.h>
#include <GLFW/glfw3.h>
#include <spdlog/spdlog.h>

#include <array>
#include <fstream>
#include <iterator>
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
    PFNGLENABLEPROC enable{};
    PFNGLDEBUGMESSAGECALLBACKPROC debugMessageCallback{};
    PFNGLVIEWPORTPROC viewport{};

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
        SYEAGINE_LOAD_GL(enable, "glEnable")
        SYEAGINE_LOAD_GL(debugMessageCallback, "glDebugMessageCallback")
        SYEAGINE_LOAD_GL(viewport, "glViewport")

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

std::string readShader(const char *path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error(std::string("Failed to open shader: ") + path);
    }

    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

GLuint compileShader(OpenGLFunctions &gl, GLenum type, const std::string &source) {
    const GLuint shader = gl.createShader(type);
    const GLchar *sourceData = source.c_str();
    gl.shaderSource(shader, 1, &sourceData, nullptr);
    gl.compileShader(shader);

    GLint compiled = GL_FALSE;
    gl.getShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        std::array<GLchar, 2048> log{};
        gl.getShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
        gl.deleteShader(shader);
        throw std::runtime_error(std::string("OpenGL shader compilation failed: ") + log.data());
    }

    return shader;
}

GLuint createProgram(OpenGLFunctions &gl, const std::string &vertexSource,
                     const std::string &fragmentSource) {
    const GLuint vertexShader = compileShader(gl, GL_VERTEX_SHADER, vertexSource);
    GLuint fragmentShader = 0;
    GLuint program = 0;

    try {
        fragmentShader = compileShader(gl, GL_FRAGMENT_SHADER, fragmentSource);
        program = gl.createProgram();
        gl.attachShader(program, vertexShader);
        gl.attachShader(program, fragmentShader);
        gl.linkProgram(program);

        GLint linked = GL_FALSE;
        gl.getProgramiv(program, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE) {
            std::array<GLchar, 2048> log{};
            gl.getProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
            throw std::runtime_error(std::string("OpenGL program link failed: ") + log.data());
        }
    } catch (...) {
        if (program != 0) {
            gl.deleteProgram(program);
        }
        if (fragmentShader != 0) {
            gl.deleteShader(fragmentShader);
        }
        gl.deleteShader(vertexShader);
        throw;
    }

    gl.deleteShader(vertexShader);
    gl.deleteShader(fragmentShader);
    return program;
}

} // namespace

struct OpenGLContext::Impl {
    GLFWwindow *window{};
    OpenGLFunctions gl;
    GLuint program{};
    GLuint vertexArray{};
    GLuint vertexBuffer{};
};

OpenGLContext::OpenGLContext(platform::Window &window) : impl_(std::make_unique<Impl>()) {
    impl_->window = static_cast<GLFWwindow *>(window.nativeHandle());
    if (impl_->window == nullptr) {
        throw std::invalid_argument("OpenGLContext requires a valid GLFW window");
    }

    glfwMakeContextCurrent(impl_->window);
    glfwSwapInterval(1);

    try {
        if (!impl_->gl.load()) {
            throw std::runtime_error("Failed to load required OpenGL functions");
        }

        const auto *version = impl_->gl.getString(GL_VERSION);
        if (version == nullptr) {
            throw std::runtime_error("OpenGL context did not report its version");
        }
        spdlog::info("OpenGL context ready (version {})", reinterpret_cast<const char *>(version));

        impl_->gl.enable(GL_DEBUG_OUTPUT);
        impl_->gl.enable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        impl_->gl.debugMessageCallback(openGLDebugMessage, nullptr);

        const std::string vertexSource = readShader(SYEAGINE_SHADER_DIR "/triangle.vert");
        const std::string fragmentSource = readShader(SYEAGINE_SHADER_DIR "/triangle.frag");
        impl_->program = createProgram(impl_->gl, vertexSource, fragmentSource);

        constexpr std::array<float, 15> vertices{
            -0.65F, -0.55F, 1.0F,  0.2F,  0.2F, 0.65F, -0.55F, 0.2F,
            1.0F,   0.3F,   0.00F, 0.65F, 0.2F, 0.4F,  1.0F,
        };

        impl_->gl.genVertexArrays(1, &impl_->vertexArray);
        impl_->gl.genBuffers(1, &impl_->vertexBuffer);
        impl_->gl.bindVertexArray(impl_->vertexArray);
        impl_->gl.bindBuffer(GL_ARRAY_BUFFER, impl_->vertexBuffer);
        impl_->gl.bufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeof(vertices)),
                             vertices.data(), GL_STATIC_DRAW);
        impl_->gl.vertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                                      5 * static_cast<GLsizei>(sizeof(float)), nullptr);
        impl_->gl.enableVertexAttribArray(0);
        impl_->gl.vertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                                      5 * static_cast<GLsizei>(sizeof(float)),
                                      reinterpret_cast<const void *>(2 * sizeof(float)));
        impl_->gl.enableVertexAttribArray(1);

        spdlog::info("Triangle shaders and vertex buffers are ready");
    } catch (...) {
        glfwMakeContextCurrent(nullptr);
        throw;
    }
}

OpenGLContext::~OpenGLContext() {
    if (impl_ != nullptr && impl_->window != nullptr) {
        glfwMakeContextCurrent(impl_->window);
        if (impl_->vertexBuffer != 0) {
            impl_->gl.deleteBuffers(1, &impl_->vertexBuffer);
        }
        if (impl_->vertexArray != 0) {
            impl_->gl.deleteVertexArrays(1, &impl_->vertexArray);
        }
        if (impl_->program != 0) {
            impl_->gl.deleteProgram(impl_->program);
        }
        glfwMakeContextCurrent(nullptr);
    }
}

void OpenGLContext::clear(float red, float green, float blue, float alpha) {
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(impl_->window, &width, &height);
    impl_->gl.viewport(0, 0, width, height);
    impl_->gl.clearColor(red, green, blue, alpha);
    impl_->gl.clear(GL_COLOR_BUFFER_BIT);
}

void OpenGLContext::drawTriangle() {
    impl_->gl.useProgram(impl_->program);
    impl_->gl.bindVertexArray(impl_->vertexArray);
    impl_->gl.drawArrays(GL_TRIANGLES, 0, 3);
}

void OpenGLContext::present() {
    glfwSwapBuffers(impl_->window);
}

} // namespace syeagine::rhi::opengl
