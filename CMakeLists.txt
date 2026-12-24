cmake_minimum_required(VERSION 3.20)

project(AsterEngine VERSION 0.1.0 LANGUAGES CXX)

option(ASTER_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(IMGUI REQUIRED IMPORTED_TARGET imgui)

add_executable(aster_sandbox
    engine/core/main.cpp
    engine/platform/window/glfw_window.cpp
    engine/rhi/opengl/opengl_context.cpp
)

target_include_directories(aster_sandbox PRIVATE engine)

target_compile_features(aster_sandbox PRIVATE cxx_std_20)
target_compile_definitions(aster_sandbox PRIVATE
    ASTER_ENGINE_VERSION="${PROJECT_VERSION}"
    ASTER_DEFAULT_CONFIG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/config/default.toml"
)
target_link_libraries(aster_sandbox PRIVATE
    glfw
    glm::glm
    spdlog::spdlog
    PkgConfig::IMGUI
)

if(MSVC)
    target_compile_options(aster_sandbox PRIVATE /W4)
    if(ASTER_WARNINGS_AS_ERRORS)
        target_compile_options(aster_sandbox PRIVATE /WX)
    endif()
else()
    target_compile_options(aster_sandbox PRIVATE -Wall -Wextra -Wpedantic)
    if(ASTER_WARNINGS_AS_ERRORS)
        target_compile_options(aster_sandbox PRIVATE -Werror)
    endif()
endif()
