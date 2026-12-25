cmake_minimum_required(VERSION 3.20)

project(Syeagine VERSION 0.1.0 LANGUAGES CXX)

option(SYEAGINE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(IMGUI REQUIRED IMPORTED_TARGET imgui)

add_executable(syeagine_sandbox
    engine/core/main.cpp
    engine/platform/window/glfw_window.cpp
    engine/rhi/opengl/opengl_context.cpp
)

target_include_directories(syeagine_sandbox PRIVATE engine)

target_compile_features(syeagine_sandbox PRIVATE cxx_std_20)
target_compile_definitions(syeagine_sandbox PRIVATE
    SYEAGINE_ENGINE_VERSION="${PROJECT_VERSION}"
    SYEAGINE_DEFAULT_CONFIG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/config/default.toml"
    SYEAGINE_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/engine/shaders/glsl/opengl"
)
target_link_libraries(syeagine_sandbox PRIVATE
    glfw
    glm::glm
    spdlog::spdlog
    PkgConfig::IMGUI
)

if(MSVC)
    target_compile_options(syeagine_sandbox PRIVATE /W4)
    if(SYEAGINE_WARNINGS_AS_ERRORS)
        target_compile_options(syeagine_sandbox PRIVATE /WX)
    endif()
else()
    target_compile_options(syeagine_sandbox PRIVATE -Wall -Wextra -Wpedantic)
    if(SYEAGINE_WARNINGS_AS_ERRORS)
        target_compile_options(syeagine_sandbox PRIVATE -Werror)
    endif()
endif()
