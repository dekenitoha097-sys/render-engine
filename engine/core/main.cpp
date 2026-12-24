#include <cstdlib>

#include <spdlog/spdlog.h>

#ifndef ASTER_ENGINE_VERSION
#define ASTER_ENGINE_VERSION "0.1.0"
#endif

int main() {
    spdlog::set_level(spdlog::level::info);
    spdlog::set_pattern("[%T] [%^%l%$] %v");

    spdlog::info("Aster Engine starting...");
    spdlog::info("Version: {}", ASTER_ENGINE_VERSION);

    return EXIT_SUCCESS;
}
