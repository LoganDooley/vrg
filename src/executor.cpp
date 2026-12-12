#include <vrg/executor.h>

#include "check.h"

// STD Includes
#include <cstddef>
#include <cstdint>
#include <vector>

namespace {
    // Converts a vrg image barrier into a vulkan one
    VkImageMemoryBarrier2 ToVulkan(const vrg::Graph& graph, const vrg::ImageBarrier& barrier) {
        const vrg::ImportedImage& image = graph.GetImage(barrier.resource);
        return VkImageMemoryBarrier2{
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
            .pNext = nullptr,
            .srcStageMask = barrier.before.stages,
            .srcAccessMask = barrier.before.access,
            .dstStageMask = barrier.after.stages,
            .dstAccessMask = barrier.after.access,
            .oldLayout = barrier.before.layout,
            .newLayout = barrier.after.layout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = image.image,
            .subresourceRange = image.range,
        };
    }

    // Converts a vrg buffer barrier into a vulkan one
    VkBufferMemoryBarrier2 ToVulkan(const vrg::Graph& graph, const vrg::BufferBarrier& barrier) {
        const vrg::ImportedBuffer& buffer = graph.GetBuffer(barrier.resource);
        return VkBufferMemoryBarrier2{
            .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2,
            .pNext = nullptr,
            .srcStageMask = barrier.before.stages,
            .srcAccessMask = barrier.before.access,
            .dstStageMask = barrier.after.stages,
            .dstAccessMask = barrier.after.access,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .buffer = buffer.buffer,
            .offset = buffer.offset,
            .size = buffer.size,
        };
    }

    // Converts all barriers that belong before the input pass and updates the value of next past them
    template <typename VulkanBarrier, typename HandleType>
    void TakeBarriers(const vrg::Graph& graph, const std::vector<vrg::Barrier<HandleType>>& barriers, vrg::PassHandle pass, std::size_t& next, std::vector<VulkanBarrier>& out) {
        out.clear();
        while (next < barriers.size() && barriers[next].dstPasses.front() == pass) {
            out.push_back(ToVulkan(graph, barriers[next]));
            next++;
        }
    }
}

namespace vrg {
    void Execute(const Graph &graph, const Plan &plan, VkCommandBuffer cmd, PFN_vkCmdPipelineBarrier2 cmdPipelineBarrier2)
    {
        detail::Check(cmd != VK_NULL_HANDLE, "Execute: VkCommandBuffer is null");
        detail::Check(cmdPipelineBarrier2 != nullptr, "Execute: cmdPipelineBarrier2 is null");
        detail::Check(plan.passCount == graph.PassCount(), "Execute: passes were added after the plan was compiled");

        std::vector<VkImageMemoryBarrier2> imageBarriers;
        std::vector<VkBufferMemoryBarrier2> bufferBarriers;
        std::size_t nextImage = 0;
        std::size_t nextBuffer = 0;

        for (std::size_t i = 0; i < graph.PassCount(); i++) {
            const PassHandle handle = graph.PassAt(i);

            // Get barriers for this pass
            TakeBarriers(graph, plan.imageBarriers, handle, nextImage, imageBarriers);
            TakeBarriers(graph, plan.bufferBarriers, handle, nextBuffer, bufferBarriers);

            if (!imageBarriers.empty() || !bufferBarriers.empty()) {
                // Establish a dependency if there are required barriers
                const VkDependencyInfo dependency {
                    .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
                    .pNext = nullptr,
                    .dependencyFlags = 0,
                    .memoryBarrierCount = 0,
                    .pMemoryBarriers = nullptr,
                    .bufferMemoryBarrierCount = static_cast<std::uint32_t>(bufferBarriers.size()),
                    .pBufferMemoryBarriers = bufferBarriers.data(),
                    .imageMemoryBarrierCount = static_cast<std::uint32_t>(imageBarriers.size()),
                    .pImageMemoryBarriers = imageBarriers.data(),
                };
                cmdPipelineBarrier2(cmd, &dependency);
            }

            const Pass& pass = graph.GetPass(handle);
            if (pass.record) {
                // Record this pass if a record function is set
                pass.record(cmd);
            }
        }
    }
}
