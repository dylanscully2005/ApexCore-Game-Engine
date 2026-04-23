#include <iostream>

#if defined(__has_include)
#  if __has_include(<vulkan/vulkan.h>) && __has_include("Engine.h")
#    include "Engine.h"
#    define APEX_ENGINE_AVAILABLE 1
#  endif
#endif

#ifndef APEX_ENGINE_AVAILABLE
#  define APEX_ENGINE_AVAILABLE 0
#endif

// --- OFFICIAL VERSION TAG ---
#define APEX_VERSION "v0.0.1-development"
// ----------------------------

int main() {
    std::cout << "==================================================" << std::endl;
    std::cout << "  APEX CORE ENGINE | Build: " << APEX_VERSION << std::endl;
    std::cout << "  Architecture: C++20 | Graphics: Vulkan 1.3" << std::endl;
    std::cout << "==================================================" << std::endl;

    Apex::Engine engine;
    engine.Run();

    std::cout << "--- System Terminated Cleanly ---" << std::endl;
    return 0;
}