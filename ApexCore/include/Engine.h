#pragma once
#include "Physics.h"
#include <vector>
#include <string>

// --- WINDOWS ARMOR ---
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
// ---------------------

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp> // NEW: For 3D transformations
#include <array>

namespace Apex {

    // --- VERTEX DATA STRUCTURE ---
    struct Vertex {
        glm::vec2 pos;
        glm::vec3 color;

        static VkVertexInputBindingDescription getBindingDescription() {
            VkVertexInputBindingDescription bindingDescription{};
            bindingDescription.binding = 0;
            bindingDescription.stride = sizeof(Vertex);
            bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
            return bindingDescription;
        }

        static std::array<VkVertexInputAttributeDescription, 2> getAttributeDescriptions() {
            std::array<VkVertexInputAttributeDescription, 2> attributeDescriptions{};
            attributeDescriptions[0].binding = 0;
            attributeDescriptions[0].location = 0;
            attributeDescriptions[0].format = VK_FORMAT_R32G32_SFLOAT;
            attributeDescriptions[0].offset = offsetof(Vertex, pos);

            attributeDescriptions[1].binding = 0;
            attributeDescriptions[1].location = 1;
            attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
            attributeDescriptions[1].offset = offsetof(Vertex, color);

            return attributeDescriptions;
        }
    };

    // --- NEW: UNIFORM BUFFER OBJECT (3D Math Container) ---
    struct UniformBufferObject {
        alignas(16) glm::mat4 model;
        alignas(16) glm::mat4 view;
        alignas(16) glm::mat4 proj;
    };

    class Engine {
    public:
        Engine();
        ~Engine();

        void Run();

    private:
        // Initialization Steps
        void InitVulkan();
        void InitImGui();
        void ProcessInput();
        void CreateSurface();
        void PickPhysicalDevice();
        void CreateLogicalDevice();
        void CreateSwapchain();
        void CreateImageViews();
        void CreateRenderPass();
        void CreateCommandPool();
        
        // --- NEW DESCRIPTOR & UBO FUNCTIONS ---
        void CreateDescriptorSetLayout();
        void CreateUniformBuffers();
        void CreateDescriptorSets();
        void UpdateUniformBuffer(float deltaTime);

        // --- MEMORY FUNCTIONS ---
        void CreateVertexBuffer();
        uint32_t FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);

        // --- PIPELINE FUNCTIONS ---
        void CreateGraphicsPipeline();
        static std::vector<char> ReadFile(const std::string& filename);
        VkShaderModule CreateShaderModule(const std::vector<char>& code);
        
        // Final Infrastructure Steps
        void CreateFramebuffers();  
        void CreateCommandBuffers();
        void CreateSyncObjects();
        
        void CleanupVulkan();

        bool m_IsRunning;
        Physics m_PhysicsSystem;
        GLFWwindow* m_Window;

        // VULKAN CORE
        VkInstance m_Instance; 
        VkSurfaceKHR m_Surface;
        VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
        VkDevice m_Device;
        VkQueue m_GraphicsQueue;
        VkQueue m_PresentQueue;
        uint32_t m_GraphicsQueueFamily;
        uint32_t m_PresentQueueFamily;

        // VULKAN SWAPCHAIN & GRAPHICS
        VkSwapchainKHR m_Swapchain;
        std::vector<VkImage> m_SwapchainImages;
        std::vector<VkImageView> m_SwapchainImageViews; 
        std::vector<VkFramebuffer> m_Framebuffers; 
        VkFormat m_SwapchainImageFormat;
        VkExtent2D m_SwapchainExtent;

        // VULKAN PIPELINE & COMMANDS
        VkRenderPass m_RenderPass;
        VkCommandPool m_CommandPool;
        VkCommandBuffer m_CommandBuffer; 
        VkDescriptorPool m_DescriptorPool;

        // --- NEW: DESCRIPTOR & UBO VARIABLES ---
        VkDescriptorSetLayout m_DescriptorSetLayout;
        VkDescriptorSet m_DescriptorSet;
        
        VkBuffer m_UniformBuffer;
        VkDeviceMemory m_UniformBufferMemory;
        void* m_UniformBufferMapped; // Persistent pointer for speed

        // --- MEMORY VARIABLES ---
        VkBuffer m_VertexBuffer;
        VkDeviceMemory m_VertexBufferMemory;

        // --- PIPELINE VARIABLES ---
        VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;
        VkPipeline m_GraphicsPipeline = VK_NULL_HANDLE;

        // SYNCHRONIZATION
        VkSemaphore m_ImageAvailableSemaphore;
        VkSemaphore m_RenderFinishedSemaphore;
        VkFence m_InFlightFence;

        // --- INPUT STATE ---
        float m_Throttle = 0.0f;
        float m_Steering = 0.0f;
    };
}