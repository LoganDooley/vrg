#pragma once

#include <vrg/compiler.h>
#include <vrg/graph.h>

// Vulkan Includes
#include <vulkan/vulkan_core.h>

namespace vrg {
    struct DeviceFunctions {
        PFN_vkCmdPipelineBarrier2 cmdPipelineBarrier2 = nullptr;
        PFN_vkCmdBeginDebugUtilsLabelEXT cmdBeginDebugUtilsLabel = nullptr;
        PFN_vkCmdEndDebugUtilsLabelEXT cmdEndDebugUtilsLabel = nullptr;
    };

    void Execute(const Graph& graph, const Plan& plan, VkCommandBuffer cmd, const DeviceFunctions& functions);
}