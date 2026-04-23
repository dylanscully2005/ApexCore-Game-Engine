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

namespace Apex {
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
        
        // --- NEW PIPELINE FUNCTIONS ---
        void CreateGraphicsPipeline();
        static std::vector<char> ReadFile(const std::string& filename);
        VkShaderModule CreateShaderModule(const std::vector<char>& code);
        
        // Final Infrastructure Steps (The "Wiring")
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

        // --- NEW PIPELINE VARIABLES ---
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