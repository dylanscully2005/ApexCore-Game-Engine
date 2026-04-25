# 1. Define the ImGui source files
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
# Added ${glm_SOURCE_DIR} so the compiler can find <glm/glm.hpp>
target_include_directories(ApexCore PUBLIC 
    include
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${glm_SOURCE_DIR}
)

# --- Find Vulkan ---
find_package(Vulkan REQUIRED)

# 4. Link Everything PUBLICly
# Added 'glm' to the list of libraries
target_link_libraries(ApexCore PUBLIC 
    glfw 
    Vulkan::Vulkan
    glm
)