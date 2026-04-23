// 1. Standard C++ Libraries
#include <iostream>
#include <chrono>
#include <thread>
#include <vector>
#include <cstdlib>
#include <fstream> 

// 2. Engine and Third-Party headers
#include "Engine.h"
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_vulkan.h"

namespace Apex {
    Engine::Engine() : m_IsRunning(false), m_Window(nullptr), m_Swapchain(VK_NULL_HANDLE) {
        std::cout << "[ApexCore] Engine Creating..." << std::endl;
        if (!glfwInit()) return;

        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        m_Window = glfwCreateWindow(1280, 720, "Precision Apex (ApexCore Engine)", nullptr, nullptr);
        m_PhysicsSystem.Initialize();
        InitVulkan();
    }

    Engine::~Engine() {
        CleanupVulkan();
        if (m_Window) glfwDestroyWindow(m_Window);
        glfwTerminate();
        std::cout << "[ApexCore] Engine Destroyed Cleanly." << std::endl;
    }

    void Engine::InitVulkan() {
        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "Precision Apex";
        appInfo.apiVersion = VK_API_VERSION_1_3;

        uint32_t glfwExtensionCount = 0;
        const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

        VkInstanceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &appInfo;
        createInfo.enabledExtensionCount = glfwExtensionCount;
        createInfo.ppEnabledExtensionNames = glfwExtensions;

        vkCreateInstance(&createInfo, nullptr, &m_Instance);
        std::cout << "[ApexCore] Vulkan Instance created." << std::endl;

        CreateSurface();
        PickPhysicalDevice();
        CreateLogicalDevice();
        CreateSwapchain();
        CreateImageViews();

        CreateRenderPass();
        CreateGraphicsPipeline(); 
        CreateCommandPool();
        InitImGui();
    }

    void Engine::CreateSurface() {
        if (glfwCreateWindowSurface(m_Instance, m_Window, nullptr, &m_Surface) != VK_SUCCESS) {
            std::cerr << "[ApexCore FATAL] Failed to create window surface!" << std::endl;
            return;
        }
        std::cout << "[ApexCore] Vulkan Window Surface created." << std::endl;
    }

    void Engine::PickPhysicalDevice() {
        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices(m_Instance, &deviceCount, nullptr);
        std::vector<VkPhysicalDevice> devices(deviceCount);
        vkEnumeratePhysicalDevices(m_Instance, &deviceCount, devices.data());
        m_PhysicalDevice = devices[0];
        std::cout << "[ApexCore] Physical GPU Selected." << std::endl;
    }

    void Engine::CreateLogicalDevice() {
        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &queueFamilyCount, nullptr);
        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &queueFamilyCount, queueFamilies.data());

        for (uint32_t i = 0; i < queueFamilyCount; i++) {
            if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) m_GraphicsQueueFamily = i;
            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(m_PhysicalDevice, i, m_Surface, &presentSupport);
            if (presentSupport) m_PresentQueueFamily = i;
        }

        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
        uint32_t uniqueQueueFamilies[] = {m_GraphicsQueueFamily, m_PresentQueueFamily};
        float queuePriority = 1.0f;
        for (uint32_t family : uniqueQueueFamilies) {
            VkDeviceQueueCreateInfo qInfo{};
            qInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            qInfo.queueFamilyIndex = family;
            qInfo.queueCount = 1;
            qInfo.pQueuePriorities = &queuePriority;
            queueCreateInfos.push_back(qInfo);
            if (m_GraphicsQueueFamily == m_PresentQueueFamily) break;
        }

        const std::vector<const char*> deviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
        VkDeviceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        createInfo.queueCreateInfoCount = (uint32_t)queueCreateInfos.size();
        createInfo.pQueueCreateInfos = queueCreateInfos.data();
        createInfo.enabledExtensionCount = (uint32_t)deviceExtensions.size();
        createInfo.ppEnabledExtensionNames = deviceExtensions.data();

        vkCreateDevice(m_PhysicalDevice, &createInfo, nullptr, &m_Device);
        vkGetDeviceQueue(m_Device, m_GraphicsQueueFamily, 0, &m_GraphicsQueue);
        vkGetDeviceQueue(m_Device, m_PresentQueueFamily, 0, &m_PresentQueue);
        std::cout << "[ApexCore] Logical Device and Queues ready." << std::endl;
    }

    void Engine::CreateSwapchain() {
        VkSurfaceCapabilitiesKHR capabilities;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_PhysicalDevice, m_Surface, &capabilities);
        m_SwapchainExtent = {1280, 720};
        m_SwapchainImageFormat = VK_FORMAT_B8G8R8A8_SRGB;

        VkSwapchainCreateInfoKHR createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        createInfo.surface = m_Surface;
        createInfo.minImageCount = capabilities.minImageCount + 1;
        createInfo.imageFormat = m_SwapchainImageFormat;
        createInfo.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
        createInfo.imageExtent = m_SwapchainExtent;
        createInfo.imageArrayLayers = 1;
        createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        createInfo.preTransform = capabilities.currentTransform;
        createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        createInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        createInfo.clipped = VK_TRUE;

        vkCreateSwapchainKHR(m_Device, &createInfo, nullptr, &m_Swapchain);
        uint32_t imageCount;
        vkGetSwapchainImagesKHR(m_Device, m_Swapchain, &imageCount, nullptr);
        m_SwapchainImages.resize(imageCount);
        vkGetSwapchainImagesKHR(m_Device, m_Swapchain, &imageCount, m_SwapchainImages.data());
        std::cout << "[ApexCore] Swapchain created with " << imageCount << " buffers." << std::endl;
    }

    void Engine::CreateImageViews() {
        m_SwapchainImageViews.resize(m_SwapchainImages.size());
        for (size_t i = 0; i < m_SwapchainImages.size(); i++) {
            VkImageViewCreateInfo createInfo{};
            createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            createInfo.image = m_SwapchainImages[i];
            createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
            createInfo.format = m_SwapchainImageFormat;
            createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            createInfo.subresourceRange.levelCount = 1;
            createInfo.subresourceRange.layerCount = 1;
            vkCreateImageView(m_Device, &createInfo, nullptr, &m_SwapchainImageViews[i]);
        }
        std::cout << "[ApexCore] Image Views created." << std::endl;
    }

    void Engine::CreateRenderPass() {
        VkAttachmentDescription colorAttachment{};
        colorAttachment.format = m_SwapchainImageFormat;
        colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; 
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

        VkAttachmentReference colorAttachmentRef{};
        colorAttachmentRef.attachment = 0;
        colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &colorAttachmentRef;

        VkRenderPassCreateInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        renderPassInfo.attachmentCount = 1;
        renderPassInfo.pAttachments = &colorAttachment;
        renderPassInfo.subpassCount = 1;
        renderPassInfo.pSubpasses = &subpass;

        vkCreateRenderPass(m_Device, &renderPassInfo, nullptr, &m_RenderPass);
        std::cout << "[ApexCore] Render Pass created." << std::endl;
    }

    std::vector<char> Engine::ReadFile(const std::string& filename) {
        std::ifstream file(filename, std::ios::ate | std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "[ApexCore FATAL] Failed to open shader file: " << filename << std::endl;
            throw std::runtime_error("failed to open file!");
        }
        size_t fileSize = (size_t)file.tellg();
        std::vector<char> buffer(fileSize);
        file.seekg(0);
        file.read(buffer.data(), fileSize);
        file.close();
        return buffer;
    }

    VkShaderModule Engine::CreateShaderModule(const std::vector<char>& code) {
        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = code.size();
        createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

        VkShaderModule shaderModule;
        if (vkCreateShaderModule(m_Device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS) {
            std::cerr << "[ApexCore FATAL] Failed to create shader module!" << std::endl;
            throw std::runtime_error("failed to create shader module!");
        }
        return shaderModule;
    }

    void Engine::CreateGraphicsPipeline() {
        auto vertShaderCode = ReadFile("C:/Users/Dylan/OneDrive/Desktop/ApexCore_project/ApexCore/shaders/triangle.vert.spv");
        auto fragShaderCode = ReadFile("C:/Users/Dylan/OneDrive/Desktop/ApexCore_project/ApexCore/shaders/triangle.frag.spv");

        VkShaderModule vertShaderModule = CreateShaderModule(vertShaderCode);
        VkShaderModule fragShaderModule = CreateShaderModule(fragShaderCode);

        VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
        vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vertShaderStageInfo.module = vertShaderModule;
        vertShaderStageInfo.pName = "main";

        VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
        fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragShaderStageInfo.module = fragShaderModule;
        fragShaderStageInfo.pName = "main";

        VkPipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};

        std::vector<VkDynamicState> dynamicStates = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dynamicState{};
        dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
        dynamicState.pDynamicStates = dynamicStates.data();

        VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
        vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInputInfo.vertexBindingDescriptionCount = 0;
        vertexInputInfo.vertexAttributeDescriptionCount = 0;

        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        inputAssembly.primitiveRestartEnable = VK_FALSE;

        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.scissorCount = 1;

        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.depthClampEnable = VK_FALSE;
        rasterizer.rasterizerDiscardEnable = VK_FALSE;
        rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer.lineWidth = 1.0f;
        rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
        rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;
        rasterizer.depthBiasEnable = VK_FALSE;

        VkPipelineMultisampleStateCreateInfo multisampling{};
        multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisampling.sampleShadingEnable = VK_FALSE;
        multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineColorBlendAttachmentState colorBlendAttachment{};
        colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        colorBlendAttachment.blendEnable = VK_FALSE;

        VkPipelineColorBlendStateCreateInfo colorBlending{};
        colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlending.logicOpEnable = VK_FALSE;
        colorBlending.attachmentCount = 1;
        colorBlending.pAttachments = &colorBlendAttachment;

        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;

        if (vkCreatePipelineLayout(m_Device, &pipelineLayoutInfo, nullptr, &m_PipelineLayout) != VK_SUCCESS) {
            throw std::runtime_error("failed to create pipeline layout!");
        }

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = shaderStages;
        pipelineInfo.pVertexInputState = &vertexInputInfo;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &rasterizer;
        pipelineInfo.pMultisampleState = &multisampling;
        pipelineInfo.pColorBlendState = &colorBlending;
        pipelineInfo.pDynamicState = &dynamicState;
        pipelineInfo.layout = m_PipelineLayout;
        pipelineInfo.renderPass = m_RenderPass;
        pipelineInfo.subpass = 0;

        if (vkCreateGraphicsPipelines(m_Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_GraphicsPipeline) != VK_SUCCESS) {
            throw std::runtime_error("failed to create graphics pipeline!");
        }
        std::cout << "[ApexCore] 3D Graphics Pipeline Created!" << std::endl;

        vkDestroyShaderModule(m_Device, fragShaderModule, nullptr);
        vkDestroyShaderModule(m_Device, vertShaderModule, nullptr);
    }

    void Engine::CreateCommandPool() {
        VkCommandPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        poolInfo.queueFamilyIndex = m_GraphicsQueueFamily;

        vkCreateCommandPool(m_Device, &poolInfo, nullptr, &m_CommandPool);
        std::cout << "[ApexCore] Command Pool created." << std::endl;
    }

    void Engine::InitImGui() {
        VkDescriptorPoolSize pool_sizes[] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 } };
        VkDescriptorPoolCreateInfo pool_info{};
        pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        pool_info.maxSets = 1;
        pool_info.poolSizeCount = 1;
        pool_info.pPoolSizes = pool_sizes;
        vkCreateDescriptorPool(m_Device, &pool_info, nullptr, &m_DescriptorPool);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui_ImplGlfw_InitForVulkan(m_Window, true);

        ImGui_ImplVulkan_InitInfo init_info = {};
        init_info.Instance = m_Instance;
        init_info.PhysicalDevice = m_PhysicalDevice;
        init_info.Device = m_Device;
        init_info.QueueFamily = m_GraphicsQueueFamily;
        init_info.Queue = m_GraphicsQueue;
        init_info.DescriptorPool = m_DescriptorPool;
        init_info.MinImageCount = 2;
        init_info.ImageCount = (uint32_t)m_SwapchainImages.size();
        init_info.RenderPass = m_RenderPass;

        ImGui_ImplVulkan_Init(&init_info);
        ImGui_ImplVulkan_CreateFontsTexture();
        std::cout << "[ApexCore] ImGui Initialized." << std::endl;
    }

    void Engine::CreateFramebuffers() {
        m_Framebuffers.resize(m_SwapchainImageViews.size());

        for (size_t i = 0; i < m_SwapchainImageViews.size(); i++) {
            VkImageView attachments[] = { m_SwapchainImageViews[i] };

            VkFramebufferCreateInfo framebufferInfo{};
            framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
            framebufferInfo.renderPass = m_RenderPass;
            framebufferInfo.attachmentCount = 1;
            framebufferInfo.pAttachments = attachments;
            framebufferInfo.width = m_SwapchainExtent.width;
            framebufferInfo.height = m_SwapchainExtent.height;
            framebufferInfo.layers = 1;

            vkCreateFramebuffer(m_Device, &framebufferInfo, nullptr, &m_Framebuffers[i]);
        }
        std::cout << "[ApexCore] Framebuffers ready." << std::endl;
    }

    void Engine::CreateCommandBuffers() {
        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.commandPool = m_CommandPool;
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandBufferCount = 1;

        vkAllocateCommandBuffers(m_Device, &allocInfo, &m_CommandBuffer);
    }

    void Engine::CreateSyncObjects() {
        VkSemaphoreCreateInfo semaphoreInfo{};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT; 

        vkCreateSemaphore(m_Device, &semaphoreInfo, nullptr, &m_ImageAvailableSemaphore);
        vkCreateSemaphore(m_Device, &semaphoreInfo, nullptr, &m_RenderFinishedSemaphore);
        vkCreateFence(m_Device, &fenceInfo, nullptr, &m_InFlightFence);
    }

   void Engine::CleanupVulkan() {
        if (m_Device != VK_NULL_HANDLE) {
            vkDeviceWaitIdle(m_Device);
        }

        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();

        if (m_PipelineLayout) vkDestroyPipelineLayout(m_Device, m_PipelineLayout, nullptr);
        if (m_GraphicsPipeline) vkDestroyPipeline(m_Device, m_GraphicsPipeline, nullptr);

        if (m_Device != VK_NULL_HANDLE) {
            vkDestroySemaphore(m_Device, m_ImageAvailableSemaphore, nullptr);
            vkDestroySemaphore(m_Device, m_RenderFinishedSemaphore, nullptr);
            vkDestroyFence(m_Device, m_InFlightFence, nullptr);

            for (auto framebuffer : m_Framebuffers) {
                vkDestroyFramebuffer(m_Device, framebuffer, nullptr);
            }
        }

        if (m_DescriptorPool) vkDestroyDescriptorPool(m_Device, m_DescriptorPool, nullptr);
        if (m_CommandPool) vkDestroyCommandPool(m_Device, m_CommandPool, nullptr);
        if (m_RenderPass) vkDestroyRenderPass(m_Device, m_RenderPass, nullptr);

        for (auto imageView : m_SwapchainImageViews) {
            vkDestroyImageView(m_Device, imageView, nullptr);
        }
        
        if (m_Swapchain != VK_NULL_HANDLE) {
            vkDestroySwapchainKHR(m_Device, m_Swapchain, nullptr);
        }

        if (m_Device != VK_NULL_HANDLE) vkDestroyDevice(m_Device, nullptr);
        if (m_Surface != VK_NULL_HANDLE) vkDestroySurfaceKHR(m_Instance, m_Surface, nullptr);
        if (m_Instance != VK_NULL_HANDLE) vkDestroyInstance(m_Instance, nullptr);

        std::cout << "[ApexCore] All Vulkan Resources Cleaned Up Cleanly." << std::endl;
    }

    void Engine::ProcessInput() {
        if (glfwGetKey(m_Window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(m_Window, true);
        }

        m_Throttle = 0.0f;
        m_Steering = 0.0f;

        if (glfwGetKey(m_Window, GLFW_KEY_W) == GLFW_PRESS) m_Throttle = 1.0f;
        if (glfwGetKey(m_Window, GLFW_KEY_S) == GLFW_PRESS) m_Throttle = -1.0f; 
        if (glfwGetKey(m_Window, GLFW_KEY_A) == GLFW_PRESS) m_Steering = -1.0f; 
        if (glfwGetKey(m_Window, GLFW_KEY_D) == GLFW_PRESS) m_Steering = 1.0f;  
    }

    void Engine::Run() {
        if (!m_Window) return;
        m_IsRunning = true;
        
        CreateFramebuffers();
        CreateCommandBuffers();
        CreateSyncObjects();

        using clock = std::chrono::high_resolution_clock;
        auto previousTime = clock::now();
        
        double accumulator = 0.0;
        const double physicsTimeStep = 1.0 / 1000.0; 
        
        double currentFPS = 0.0;
        int frameCount = 0;
        auto fpsTimer = clock::now();

        while (m_IsRunning && !glfwWindowShouldClose(m_Window)) {
            glfwPollEvents();
            ProcessInput(); 

            m_PhysicsSystem.SetInputs(m_Throttle, m_Steering);

            auto currentTime = clock::now();
            std::chrono::duration<double> elapsedTime = currentTime - previousTime;
            previousTime = currentTime;
            
            double frameTime = elapsedTime.count();
            if (frameTime > 0.25) frameTime = 0.25; 

            accumulator += frameTime;

            while (accumulator >= physicsTimeStep) {
                m_PhysicsSystem.Step(physicsTimeStep);
                accumulator -= physicsTimeStep;
            }

            frameCount++;
            if (std::chrono::duration<double>(currentTime - fpsTimer).count() >= 1.0) {
                currentFPS = (double)frameCount;
                frameCount = 0;
                fpsTimer = currentTime;
            }

            vkWaitForFences(m_Device, 1, &m_InFlightFence, VK_TRUE, UINT64_MAX);
            vkResetFences(m_Device, 1, &m_InFlightFence);

            uint32_t imageIndex;
            vkAcquireNextImageKHR(m_Device, m_Swapchain, UINT64_MAX, m_ImageAvailableSemaphore, VK_NULL_HANDLE, &imageIndex);

            vkResetCommandBuffer(m_CommandBuffer, 0);
            VkCommandBufferBeginInfo beginInfo{};
            beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            vkBeginCommandBuffer(m_CommandBuffer, &beginInfo);

            VkRenderPassBeginInfo renderPassInfo{};
            renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            renderPassInfo.renderPass = m_RenderPass;
            renderPassInfo.framebuffer = m_Framebuffers[imageIndex];
            renderPassInfo.renderArea.offset = {0, 0};
            renderPassInfo.renderArea.extent = m_SwapchainExtent;

            VkClearValue clearColor = {{{0.1f, 0.1f, 0.1f, 1.0f}}}; 
            renderPassInfo.clearValueCount = 1;
            renderPassInfo.pClearValues = &clearColor;

            vkCmdBeginRenderPass(m_CommandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
            
            // --- NEW: DRAW THE 3D SCENE ---
            // 1. Bind our new massive Graphics Pipeline
            vkCmdBindPipeline(m_CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_GraphicsPipeline);

            // 2. Set the Viewport (The camera frame)
            VkViewport viewport{};
            viewport.x = 0.0f;
            viewport.y = 0.0f;
            viewport.width = (float)m_SwapchainExtent.width;
            viewport.height = (float)m_SwapchainExtent.height;
            viewport.minDepth = 0.0f;
            viewport.maxDepth = 1.0f;
            vkCmdSetViewport(m_CommandBuffer, 0, 1, &viewport);

            // 3. Set the Scissor (Cut off anything rendering outside the window)
            VkRect2D scissor{};
            scissor.offset = {0, 0};
            scissor.extent = m_SwapchainExtent;
            vkCmdSetScissor(m_CommandBuffer, 0, 1, &scissor);

            // 4. THE COMMAND: Draw 3 points, 1 instance, starting at index 0.
            vkCmdDraw(m_CommandBuffer, 3, 1, 0, 0); 
            // ------------------------------
            
            ImGui_ImplVulkan_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            
            ImGui::Begin("ApexCore v0.0.1-development");
            ImGui::Text("FPS: %.1f", currentFPS);
            ImGui::Text("Frame Time: %.3f ms", frameTime * 1000.0);
            ImGui::Separator();
            ImGui::Text("Physics Thread: 1000Hz Deterministic");
            ImGui::Text("Accumulator Remainder: %.5f", accumulator);
            ImGui::Separator();
            
            ImGui::Text("--- LIVE TELEMETRY ---");
            ImGui::Text("Throttle: %.1f", m_Throttle);
            ImGui::Text("Steering: %.1f", m_Steering);
            ImGui::Separator();
            
            ImGui::Text("--- VEHICLE DYNAMICS ---");
            ImGui::Text("Speed: %.1f km/h", m_PhysicsSystem.GetSpeedKMH());
            ImGui::Text("Heading: %.1f deg", m_PhysicsSystem.GetHeading());
            
            ImGui::End();
            
            ImGui::Render();
            ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), m_CommandBuffer);
            
            vkCmdEndRenderPass(m_CommandBuffer);
            vkEndCommandBuffer(m_CommandBuffer);

            VkSubmitInfo submitInfo{};
            submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
            VkSemaphore waitSemaphores[] = {m_ImageAvailableSemaphore};
            VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
            submitInfo.waitSemaphoreCount = 1;
            submitInfo.pWaitSemaphores = waitSemaphores;
            submitInfo.pWaitDstStageMask = waitStages;
            submitInfo.commandBufferCount = 1;
            submitInfo.pCommandBuffers = &m_CommandBuffer;
            VkSemaphore signalSemaphores[] = {m_RenderFinishedSemaphore};
            submitInfo.signalSemaphoreCount = 1;
            submitInfo.pSignalSemaphores = signalSemaphores;

            vkQueueSubmit(m_GraphicsQueue, 1, &submitInfo, m_InFlightFence);

            VkPresentInfoKHR presentInfo{};
            presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
            presentInfo.waitSemaphoreCount = 1;
            presentInfo.pWaitSemaphores = signalSemaphores;
            presentInfo.swapchainCount = 1;
            presentInfo.pSwapchains = &m_Swapchain;
            presentInfo.pImageIndices = &imageIndex;

            vkQueuePresentKHR(m_PresentQueue, &presentInfo);
        }
        vkDeviceWaitIdle(m_Device); 
    }
}