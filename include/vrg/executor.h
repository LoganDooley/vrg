#pragma once

#include <vrg/compiler.h>
#include <vrg/graph.h>

// Vulkan Includes
#include <vulkan/vulkan_core.h>

namespace vrg {
    void Execute(const Graph& graph, const Plan& plan, VkCommandBuffer cmd, PFN_vkCmdPipelineBarrier2 cmdPipelineBarrier2);
}