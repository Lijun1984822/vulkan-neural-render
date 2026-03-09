#pragma once

#include <volk.h>

// SDL_vulkan.h undefines VK_DEFINE_HANDLE when VULKAN_H_ is not set.
// Volk includes vulkan_core.h directly (not vulkan.h), so VULKAN_H_ is absent.
// Define it here so SDL_vulkan.h skips its destructive undef.
#ifndef VULKAN_H_
#define VULKAN_H_ 1
#endif

#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include <vk_mem_alloc.h>

#include <vector>
#include <stdexcept>
#include <cstdint>

struct FrameData {
    VkCommandBuffer cmd;
    VkSemaphore imageAvailable;
    VkSemaphore renderFinished;
    VkFence inFlight;
};

class VulkanEngine {
public:
    void init(SDL_Window* window);
    void cleanup();

    // Frame lifecycle
    bool beginFrame(VkCommandBuffer& cmd, uint32_t& imageIndex);
    void endFrame(uint32_t imageIndex);

    // Accessors
    VkDevice device() const { return device_; }
    VkPhysicalDevice physicalDevice() const { return physicalDevice_; }
    VkQueue graphicsQueue() const { return graphicsQueue_; }
    VkCommandPool commandPool() const { return commandPool_; }
    VmaAllocator allocator() const { return allocator_; }
    VkFormat swapchainFormat() const { return swapFormat_; }
    VkExtent2D swapchainExtent() const { return swapExtent_; }
    const std::vector<VkImageView>& swapchainImageViews() const { return swapImageViews_; }
    uint32_t swapchainImageCount() const { return (uint32_t)swapImages_.size(); }

private:
    void createInstance(SDL_Window* window);
    void createSurface(SDL_Window* window);
    void pickPhysicalDevice();
    void createDevice();
    void createSwapchain();
    void createCommandPool();
    void createSyncObjects();
    void createAllocator();

    VkInstance instance_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue graphicsQueue_ = VK_NULL_HANDLE;
    uint32_t graphicsFamily_ = 0;

    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    VkFormat swapFormat_;
    VkExtent2D swapExtent_;
    std::vector<VkImage> swapImages_;
    std::vector<VkImageView> swapImageViews_;

    VkCommandPool commandPool_ = VK_NULL_HANDLE;

    static constexpr int FRAMES_IN_FLIGHT = 2;
    FrameData frames_[FRAMES_IN_FLIGHT];
    uint32_t currentFrame_ = 0;

    VmaAllocator allocator_ = VK_NULL_HANDLE;

#ifndef NDEBUG
    VkDebugUtilsMessengerEXT debugMessenger_ = VK_NULL_HANDLE;
#endif
};
