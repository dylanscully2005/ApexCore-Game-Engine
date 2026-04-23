# 1. Define the ImGui source files (Assuming FetchContent was used in the Master file)
# If you haven't added the FetchContent to the Master CMake yet, let me know.
set(IMGUI_SRCS
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)

# 2. Add ApexCore and include ImGui sources
add_library(ApexCore STATIC 
    src/Engine.cpp 
    src/Physics.cpp
    ${IMGUI_SRCS}
)

# 3. Setup Include Directories
target_include_directories(ApexCore PUBLIC 
    include
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

# --- Download and Link GLFW ---
include(FetchContent)
FetchContent_Declare(
    glfw
    URL https://github.com/glfw/glfw/archive/refs/tags/3.3.8.zip
    DOWNLOAD_EXTRACT_TIMESTAMP true
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# --- Find Vulkan ---
find_package(Vulkan REQUIRED)

# 4. Link Everything PUBLICly
target_link_libraries(ApexCore PUBLIC glfw Vulkan::Vulkan)