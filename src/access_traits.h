#pragma once

#include <vrg/resource.h>
#include <vrg/usage.h>

#include <vulkan/vulkan_core.h>

#include <cstdint>

namespace vrg::detail {
    constexpr std::uint8_t PassTypeBit(PassType type) noexcept {
        return static_cast<std::uint8_t>(1u << static_cast<std::uint8_t>(type));
    }

    // Properties of an access
    struct AccessTraits {
        Access access;
        VkPipelineStageFlags2 fixedStages;
        VkAccessFlags2 accessMask;
        VkImageLayout layout;
        bool isShaderAccess;
        bool isWrite;
        bool appliesToImage;
        bool appliesToBuffer;
        std::uint8_t allowedPassTypes;
    };

    const AccessTraits& GetAccessTraits(Access access);

    VkPipelineStageFlags2 ToPipelineStages(ShaderStage stages);

    ResourceState Resolve(const Usage& usage);
}