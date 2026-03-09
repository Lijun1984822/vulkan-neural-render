#pragma once

#include "vulkan_engine.h"
#include <array>

class NeuralRenderer {
public:
    void init(VulkanEngine& engine);
    void render(VulkanEngine& engine, VkCommandBuffer cmd, uint32_t imageIndex, float time);
    void cleanup(VulkanEngine& engine);

private:
    void createStorageImage(VulkanEngine& engine);
    void createComputePipeline(VulkanEngine& engine);
    void createGraphicsPipeline(VulkanEngine& engine);
    void createDescriptorSets(VulkanEngine& engine);
    void createRenderPass(VulkanEngine& engine);
    void createFramebuffers(VulkanEngine& engine);

    // Compute
    VkPipeline computePipeline_ = VK_NULL_HANDLE;
    VkPipelineLayout computeLayout_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout computeSetLayout_ = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool_ = VK_NULL_HANDLE;
    VkDescriptorSet computeSet_ = VK_NULL_HANDLE;

    // Storage image (compute output)
    VkImage storageImage_ = VK_NULL_HANDLE;
    VkImageView storageImageView_ = VK_NULL_HANDLE;
    VmaAllocation storageAlloc_ = VK_NULL_HANDLE;

    // Graphics (fullscreen display)
    VkPipeline graphicsPipeline_ = VK_NULL_HANDLE;
    VkPipelineLayout graphicsLayout_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout graphicsSetLayout_ = VK_NULL_HANDLE;
    VkDescriptorSet graphicsSet_ = VK_NULL_HANDLE;
    VkSampler sampler_ = VK_NULL_HANDLE;
    VkRenderPass renderPass_ = VK_NULL_HANDLE;
    std::vector<VkFramebuffer> framebuffers_;

    struct PushConstants {
        float time;
        float aspectRatio;
        uint32_t width;
        uint32_t height;
    };

    static std::vector<uint32_t> loadShader(const char* path);
};
