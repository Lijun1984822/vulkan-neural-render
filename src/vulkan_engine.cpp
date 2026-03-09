#include "vulkan_engine.h"
#include <algorithm>
#include <cstring>
#include <cstdio>

#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>

#ifndef NDEBUG
static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT* data, void*) {
    if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        fprintf(stderr, "[Vulkan] %s\n", data->pMessage);
    return VK_FALSE;
}
#endif

void VulkanEngine::init(SDL_Window* window) {
    if (volkInitialize() != VK_SUCCESS)
        throw std::runtime_error("Failed to init Volk");

    createInstance(window);
    volkLoadInstance(instance_);
    createSurface(window);
    pickPhysicalDevice();
    createDevice();
    volkLoadDevice(device_);
    createAllocator();
    createSwapchain();
    createCommandPool();
    createSyncObjects();
}

void VulkanEngine::createInstance(SDL_Window* window) {
    VkApplicationInfo appInfo{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    appInfo.pApplicationName = "Neural Render";
    appInfo.apiVersion = VK_API_VERSION_1_2;

    unsigned int sdlExtCount = 0;
    SDL_Vulkan_GetInstanceExtensions(window, &sdlExtCount, nullptr);
    std::vector<const char*> extensions(sdlExtCount);
    SDL_Vulkan_GetInstanceExtensions(window, &sdlExtCount, extensions.data());

    std::vector<const char*> layers;
#ifndef NDEBUG
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    layers.push_back("VK_LAYER_KHRONOS_validation");
#endif

    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ci.pApplicationInfo = &appInfo;
    ci.enabledExtensionCount = (uint32_t)extensions.size();
    ci.ppEnabledExtensionNames = extensions.data();
    ci.enabledLayerCount = (uint32_t)layers.size();
    ci.ppEnabledLayerNames = layers.data();

    if (vkCreateInstance(&ci, nullptr, &instance_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create Vulkan instance");

#ifndef NDEBUG
    volkLoadInstance(instance_);
    VkDebugUtilsMessengerCreateInfoEXT dci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    dci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                          VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    dci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                      VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    dci.pfnUserCallback = debugCallback;
    vkCreateDebugUtilsMessengerEXT(instance_, &dci, nullptr, &debugMessenger_);
#endif
}

void VulkanEngine::createSurface(SDL_Window* window) {
    if (!SDL_Vulkan_CreateSurface(window, instance_, &surface_))
        throw std::runtime_error("Failed to create Vulkan surface");
}

void VulkanEngine::pickPhysicalDevice() {
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance_, &count, nullptr);
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(instance_, &count, devices.data());

    for (auto& dev : devices) {
        uint32_t qfCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(dev, &qfCount, nullptr);
        std::vector<VkQueueFamilyProperties> qfs(qfCount);
        vkGetPhysicalDeviceQueueFamilyProperties(dev, &qfCount, qfs.data());

        for (uint32_t i = 0; i < qfCount; i++) {
            VkBool32 present = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(dev, i, surface_, &present);
            if ((qfs[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) &&
                present) {
                physicalDevice_ = dev;
                graphicsFamily_ = i;
                return;
            }
        }
    }
    throw std::runtime_error("No suitable GPU found");
}

void VulkanEngine::createDevice() {
    float priority = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = graphicsFamily_;
    qci.queueCount = 1;
    qci.pQueuePriorities = &priority;

    const char* exts[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

    VkPhysicalDeviceFeatures features{};

    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = 1;
    dci.ppEnabledExtensionNames = exts;
    dci.pEnabledFeatures = &features;

    if (vkCreateDevice(physicalDevice_, &dci, nullptr, &device_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create device");

    vkGetDeviceQueue(device_, graphicsFamily_, 0, &graphicsQueue_);
}

void VulkanEngine::createAllocator() {
    VmaVulkanFunctions vkFuncs{};
    vkFuncs.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
    vkFuncs.vkGetDeviceProcAddr = vkGetDeviceProcAddr;
    vkFuncs.vkAllocateMemory = vkAllocateMemory;
    vkFuncs.vkFreeMemory = vkFreeMemory;
    vkFuncs.vkMapMemory = vkMapMemory;
    vkFuncs.vkUnmapMemory = vkUnmapMemory;
    vkFuncs.vkFlushMappedMemoryRanges = vkFlushMappedMemoryRanges;
    vkFuncs.vkInvalidateMappedMemoryRanges = vkInvalidateMappedMemoryRanges;
    vkFuncs.vkBindBufferMemory = vkBindBufferMemory;
    vkFuncs.vkBindImageMemory = vkBindImageMemory;
    vkFuncs.vkGetBufferMemoryRequirements = vkGetBufferMemoryRequirements;
    vkFuncs.vkGetImageMemoryRequirements = vkGetImageMemoryRequirements;
    vkFuncs.vkCreateBuffer = vkCreateBuffer;
    vkFuncs.vkDestroyBuffer = vkDestroyBuffer;
    vkFuncs.vkCreateImage = vkCreateImage;
    vkFuncs.vkDestroyImage = vkDestroyImage;
    vkFuncs.vkCmdCopyBuffer = vkCmdCopyBuffer;
    vkFuncs.vkGetBufferMemoryRequirements2KHR = vkGetBufferMemoryRequirements2;
    vkFuncs.vkGetImageMemoryRequirements2KHR = vkGetImageMemoryRequirements2;
    vkFuncs.vkBindBufferMemory2KHR = vkBindBufferMemory2;
    vkFuncs.vkBindImageMemory2KHR = vkBindImageMemory2;
    vkFuncs.vkGetPhysicalDeviceMemoryProperties = vkGetPhysicalDeviceMemoryProperties;
    vkFuncs.vkGetPhysicalDeviceProperties = vkGetPhysicalDeviceProperties;

    VmaAllocatorCreateInfo aci{};
    aci.physicalDevice = physicalDevice_;
    aci.device = device_;
    aci.instance = instance_;
    aci.pVulkanFunctions = &vkFuncs;
    aci.vulkanApiVersion = VK_API_VERSION_1_2;

    if (vmaCreateAllocator(&aci, &allocator_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create VMA allocator");
}

void VulkanEngine::createSwapchain() {
    VkSurfaceCapabilitiesKHR caps;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice_, surface_, &caps);

    uint32_t fmtCount;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice_, surface_, &fmtCount, nullptr);
    std::vector<VkSurfaceFormatKHR> fmts(fmtCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice_, surface_, &fmtCount, fmts.data());

    swapFormat_ = fmts[0].format;
    VkColorSpaceKHR colorSpace = fmts[0].colorSpace;
    for (auto& f : fmts) {
        if (f.format == VK_FORMAT_B8G8R8A8_UNORM &&
            f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            swapFormat_ = f.format;
            colorSpace = f.colorSpace;
            break;
        }
    }

    swapExtent_ = caps.currentExtent;
    if (swapExtent_.width == UINT32_MAX) {
        swapExtent_ = {800, 600};
    }

    uint32_t imageCount = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount)
        imageCount = caps.maxImageCount;

    VkSwapchainCreateInfoKHR sci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    sci.surface = surface_;
    sci.minImageCount = imageCount;
    sci.imageFormat = swapFormat_;
    sci.imageColorSpace = colorSpace;
    sci.imageExtent = swapExtent_;
    sci.imageArrayLayers = 1;
    sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sci.preTransform = caps.currentTransform;
    sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    sci.clipped = VK_TRUE;

    if (vkCreateSwapchainKHR(device_, &sci, nullptr, &swapchain_) != VK_SUCCESS)
        throw std::runtime_error("Failed to create swapchain");

    vkGetSwapchainImagesKHR(device_, swapchain_, &imageCount, nullptr);
    swapImages_.resize(imageCount);
    vkGetSwapchainImagesKHR(device_, swapchain_, &imageCount, swapImages_.data());

    swapImageViews_.resize(imageCount);
    for (uint32_t i = 0; i < imageCount; i++) {
        VkImageViewCreateInfo vci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vci.image = swapImages_[i];
        vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vci.format = swapFormat_;
        vci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCreateImageView(device_, &vci, nullptr, &swapImageViews_[i]);
    }
}

void VulkanEngine::createCommandPool() {
    VkCommandPoolCreateInfo ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    ci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    ci.queueFamilyIndex = graphicsFamily_;
    vkCreateCommandPool(device_, &ci, nullptr, &commandPool_);

    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = commandPool_;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1;
    for (auto& f : frames_)
        vkAllocateCommandBuffers(device_, &ai, &f.cmd);
}

void VulkanEngine::createSyncObjects() {
    VkSemaphoreCreateInfo sci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (auto& f : frames_) {
        vkCreateSemaphore(device_, &sci, nullptr, &f.imageAvailable);
        vkCreateSemaphore(device_, &sci, nullptr, &f.renderFinished);
        vkCreateFence(device_, &fci, nullptr, &f.inFlight);
    }
}

bool VulkanEngine::beginFrame(VkCommandBuffer& cmd, uint32_t& imageIndex) {
    auto& frame = frames_[currentFrame_];
    vkWaitForFences(device_, 1, &frame.inFlight, VK_TRUE, UINT64_MAX);

    VkResult result = vkAcquireNextImageKHR(device_, swapchain_, UINT64_MAX,
                                             frame.imageAvailable, VK_NULL_HANDLE, &imageIndex);
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
        return false;

    vkResetFences(device_, 1, &frame.inFlight);
    vkResetCommandBuffer(frame.cmd, 0);

    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(frame.cmd, &bi);

    cmd = frame.cmd;
    return true;
}

void VulkanEngine::endFrame(uint32_t imageIndex) {
    auto& frame = frames_[currentFrame_];
    vkEndCommandBuffer(frame.cmd);

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.waitSemaphoreCount = 1;
    si.pWaitSemaphores = &frame.imageAvailable;
    si.pWaitDstStageMask = &waitStage;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &frame.cmd;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores = &frame.renderFinished;

    vkQueueSubmit(graphicsQueue_, 1, &si, frame.inFlight);

    VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores = &frame.renderFinished;
    pi.swapchainCount = 1;
    pi.pSwapchains = &swapchain_;
    pi.pImageIndices = &imageIndex;
    vkQueuePresentKHR(graphicsQueue_, &pi);

    currentFrame_ = (currentFrame_ + 1) % FRAMES_IN_FLIGHT;
}

void VulkanEngine::cleanup() {
    vkDeviceWaitIdle(device_);

    for (auto& f : frames_) {
        vkDestroySemaphore(device_, f.imageAvailable, nullptr);
        vkDestroySemaphore(device_, f.renderFinished, nullptr);
        vkDestroyFence(device_, f.inFlight, nullptr);
    }
    vkDestroyCommandPool(device_, commandPool_, nullptr);

    for (auto& iv : swapImageViews_)
        vkDestroyImageView(device_, iv, nullptr);
    vkDestroySwapchainKHR(device_, swapchain_, nullptr);

    vmaDestroyAllocator(allocator_);
    vkDestroyDevice(device_, nullptr);
    vkDestroySurfaceKHR(instance_, surface_, nullptr);

#ifndef NDEBUG
    if (debugMessenger_)
        vkDestroyDebugUtilsMessengerEXT(instance_, debugMessenger_, nullptr);
#endif
    vkDestroyInstance(instance_, nullptr);
}
