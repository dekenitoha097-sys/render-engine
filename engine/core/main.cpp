#include <cstdlib>

#include <spdlog/spdlog.h>

#ifndef SYEAGINE_ENGINE_VERSION
#define SYEAGINE_ENGINE_VERSION "0.1.0"
#endif

int main() {
    spdlog::set_level(spdlog::level::info);
    spdlog::set_pattern("[%T] [%^%l%$] %v");

    spdlog::info("Syeagine starting...");
    spdlog::info("Version: {}", SYEAGINE_ENGINE_VERSION);

    return EXIT_SUCCESS;
}
