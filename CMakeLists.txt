cmake_minimum_required(VERSION 3.20)

project(Syeagine VERSION 0.1.0 LANGUAGES CXX)

option(SYEAGINE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(IMGUI REQUIRED IMPORTED_TARGET imgui)

function(syeagine_configure_target target)
    target_compile_features(${target} PRIVATE cxx_std_20)
    target_compile_definitions(${target} PRIVATE
        SYEAGINE_ENGINE_VERSION="${PROJECT_VERSION}"
        SYEAGINE_DEFAULT_CONFIG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/config/default.toml"
    )

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(SYEAGINE_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(SYEAGINE_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()

add_executable(syeagine_sandbox engine/core/main.cpp)
syeagine_configure_target(syeagine_sandbox)
target_link_libraries(syeagine_sandbox PRIVATE spdlog::spdlog)

add_library(syeagine_rhi
    engine/rhi/render_device.cpp
    engine/rhi/null/null_render_device.cpp
    engine/rhi/opengl/opengl_render_device.cpp
)
syeagine_configure_target(syeagine_rhi)
target_compile_features(syeagine_rhi PUBLIC cxx_std_20)
target_include_directories(syeagine_rhi
    PUBLIC engine/rhi/include
    PRIVATE engine
)
target_link_libraries(syeagine_rhi PUBLIC glfw spdlog::spdlog)

add_executable(syeagine_triangle
    examples/triangle/main.cpp
    engine/platform/window/glfw_window.cpp
)
syeagine_configure_target(syeagine_triangle)
target_include_directories(syeagine_triangle PRIVATE engine)
target_compile_definitions(syeagine_triangle PRIVATE
    SYEAGINE_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/engine/shaders/glsl/opengl"
)
target_link_libraries(syeagine_triangle PRIVATE
    syeagine_rhi
    glfw
    spdlog::spdlog
)

add_executable(syeagine_scene3d
    examples/scene3d/main.cpp
    engine/platform/window/glfw_window.cpp
)
syeagine_configure_target(syeagine_scene3d)
target_include_directories(syeagine_scene3d PRIVATE engine)
target_compile_definitions(syeagine_scene3d PRIVATE
    SYEAGINE_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/engine/shaders/glsl/opengl"
)
target_link_libraries(syeagine_scene3d PRIVATE
    syeagine_rhi
    glfw
    glm::glm
    spdlog::spdlog
)

include(CTest)
if(BUILD_TESTING)
    add_executable(syeagine_rhi_factory_test tests/unit/rhi_factory_test.cpp)
    syeagine_configure_target(syeagine_rhi_factory_test)
    target_link_libraries(syeagine_rhi_factory_test PRIVATE syeagine_rhi)
    add_test(NAME syeagine.rhi.backend_selection COMMAND syeagine_rhi_factory_test)
endif()
