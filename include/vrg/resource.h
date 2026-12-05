#pragma once

// Vulkan Includes
#include <vulkan/vulkan_core.h>

// STD Includes
#include <string>

namespace vrg {
    // What last touched a resource
    struct ResourceState {
        VkPipelineStageFlags2 stages = VK_PIPELINE_STAGE_2_NONE;
        VkAccessFlags2 access = VK_ACCESS_2_NONE;
        VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED; // Ignored for buffers
    };

    struct ImportedImage {
        std::string name;
        VkImage image = VK_NULL_HANDLE;
        VkImageSubresourceRange range{};
        ResourceState initialState{};
    };

    struct ImportedBuffer {
        std::string name;
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceSize offset = 0;
        VkDeviceSize size = VK_WHOLE_SIZE;
        ResourceState initialState{};
    };
}