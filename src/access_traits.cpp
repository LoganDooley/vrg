#include "access_traits.h"

#include "check.h"

#include <array>
#include <cstddef>

namespace {
    using vrg::Access;
    using vrg::PassType;
    using vrg::ShaderStage;
    using vrg::detail::AccessTraits;
    using vrg::detail::PassTypeBit;

    constexpr std::uint8_t kGraphics = PassTypeBit(PassType::Graphics);
    constexpr std::uint8_t kGraphicsOrCompute = PassTypeBit(PassType::Graphics) | PassTypeBit(PassType::Compute) | PassTypeBit(PassType::Raytracing);
    constexpr std::uint8_t kAny = kGraphicsOrCompute | PassTypeBit(PassType::Transfer);

    constexpr VkPipelineStageFlags2 kDepthTests =
        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;

    // In order: access, fixedStages, accessMask, layout,
    //          isShaderAccess, isWrite, appliesToImage, appliesToBuffer, allowedPassTypes
    constexpr std::array<AccessTraits, static_cast<std::size_t>(Access::Count)> kAccessTraits{{
        // Shader accesses
        {Access::ShaderSampledRead, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, true, false, true, false, kGraphicsOrCompute},
        {Access::ShaderStorageRead, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
            VK_IMAGE_LAYOUT_GENERAL, true, false, true, true, kGraphicsOrCompute},
        {Access::ShaderStorageWrite, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
            VK_IMAGE_LAYOUT_GENERAL, true, true, true, true, kGraphicsOrCompute},
        {Access::ShaderStorageReadWrite, VK_PIPELINE_STAGE_2_NONE,
            VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
            VK_IMAGE_LAYOUT_GENERAL, true, true, true, true, kGraphicsOrCompute},
        {Access::UniformRead, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_UNIFORM_READ_BIT,
            VK_IMAGE_LAYOUT_UNDEFINED, true, false, false, true, kGraphicsOrCompute},

        // Attachments
        {Access::ColorAttachment, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, false, true, true, false, kGraphics},
        {Access::DepthStencilWrite, kDepthTests,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
            VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, false, true, true, false, kGraphics},
        {Access::DepthStencilRead, kDepthTests, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
            VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, false, false, true, false, kGraphics},

        // Fixed-function buffer inputs
        {Access::VertexBuffer, VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT,
            VK_IMAGE_LAYOUT_UNDEFINED, false, false, false, true, kGraphics},
        {Access::IndexBuffer, VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT, VK_ACCESS_2_INDEX_READ_BIT,
            VK_IMAGE_LAYOUT_UNDEFINED, false, false, false, true, kGraphics},
        {Access::IndirectArgs, VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT,
            VK_IMAGE_LAYOUT_UNDEFINED, false, false, false, true, kGraphicsOrCompute},

        // Transfer commands


        
        {Access::CopySrc, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, false, false, true, true, kAny},
        {Access::CopyDst, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, false, true, true, true, kAny},
        {Access::BlitSrc, VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, false, false, true, false, kGraphics},
        {Access::BlitDst, VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, false, true, true, false, kGraphics},
        {Access::ResolveSrc, VK_PIPELINE_STAGE_2_RESOLVE_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, false, false, true, false, kGraphics},
        {Access::ResolveDst, VK_PIPELINE_STAGE_2_RESOLVE_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, false, true, true, false, kGraphics},
        {Access::Clear, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, false, true, true, true, kGraphicsOrCompute},

        // Acceleration structures
        {Access::AccelStructBuildInput, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
            VK_ACCESS_2_SHADER_READ_BIT, VK_IMAGE_LAYOUT_UNDEFINED, false, false, false, true, kGraphicsOrCompute},
        {Access::AccelStructWrite, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
            VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_IMAGE_LAYOUT_UNDEFINED,
            false, true, false, true, kGraphicsOrCompute},
        {Access::AccelStructRead, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR,
            VK_IMAGE_LAYOUT_UNDEFINED, true, false, false, true, kGraphicsOrCompute},

        // Host
        {Access::HostRead, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT,
            VK_IMAGE_LAYOUT_GENERAL, false, false, true, true, kAny},
        {Access::HostWrite, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_WRITE_BIT,
            VK_IMAGE_LAYOUT_GENERAL, false, true, true, true, kAny},

        // Present
        {Access::Present, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
            VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, false, false, true, false, kGraphics},
    }};

    constexpr bool RowsMatchIndices() {
        for (std::size_t i = 0; i < kAccessTraits.size(); i++) {
            if (kAccessTraits[i].access != static_cast<Access>(i)) {
                return false;
            }
        }

        return true;
    }
    static_assert(RowsMatchIndices(), "kAccessTraits rows are not in Access enum order");

    struct StageMapping {
        ShaderStage stage;
        VkPipelineStageFlags2 pipelineStage;
    };

    constexpr std::array<StageMapping, 6> kStageMappings{{
        {ShaderStage::Vertex, VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT},
        {ShaderStage::Fragment, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT},
        {ShaderStage::Compute, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT},
        {ShaderStage::Task, VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT},
        {ShaderStage::Mesh, VK_PIPELINE_STAGE_2_MESH_SHADER_BIT_EXT},
        {ShaderStage::RayTracing, VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR},
    }};

    constexpr ShaderStage CombinedMappedStages() {
        ShaderStage result = ShaderStage::None;
        for (const StageMapping& mapping : kStageMappings) {
            result |= mapping.stage;
        }
        return result;
    }
    static_assert(CombinedMappedStages() == ShaderStage::All, "kStageMappings is missing a ShaderStage");
}

namespace vrg::detail {
    const AccessTraits& GetAccessTraits(Access access) {
        const auto index = static_cast<std::size_t>(access);
        Check(index < kAccessTraits.size(), "GetAccessTraits: invalid access");
        return kAccessTraits[index];
    }

    VkPipelineStageFlags2 ToPipelineStages(ShaderStage stages) {
        VkPipelineStageFlags2 result = VK_PIPELINE_STAGE_2_NONE;
        for (const StageMapping& mapping : kStageMappings) {
            if (HasAny(stages & mapping.stage)) {
                result |= mapping.pipelineStage;
            }
        }

        return result;
    }

    ResourceState Resolve(const Usage& usage) {
        const AccessTraits& traits = GetAccessTraits(usage.access);
        return ResourceState {
            .stages = traits.isShaderAccess ? ToPipelineStages(usage.stages) : traits.fixedStages,
            .access = traits.accessMask,
            .layout = traits.layout,
        };
    }
}