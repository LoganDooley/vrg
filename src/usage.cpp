#include <vrg/usage.h>

// STD Includes
#include <array>

namespace {
    struct StageName {
        vrg::ShaderStage stage;
        std::string_view name;
    };

    constexpr std::array<StageName, 6> kStageNames{{
        {vrg::ShaderStage::Vertex, "Vertex"},
        {vrg::ShaderStage::Fragment, "Fragment"},
        {vrg::ShaderStage::Compute, "Compute"},
        {vrg::ShaderStage::Task, "Task"},
        {vrg::ShaderStage::Mesh, "Mesh"},
        {vrg::ShaderStage::RayTracing, "RayTracing"},
    }};

    constexpr vrg::ShaderStage CombinedTableStages() {
        vrg::ShaderStage result = vrg::ShaderStage::None;
        for (const StageName& entry : kStageNames) {
            result |= entry.stage;
        }
        return result;
    }
    static_assert(CombinedTableStages() == vrg::ShaderStage::All,
                "kStageNames is missing a ShaderStage");
}

namespace vrg{
    std::string_view ToString(Access access)
    {
        switch (access)
        {
        case Access::ShaderSampledRead:
            return "ShaderSampledRead";
        case Access::ShaderStorageRead:
            return "ShaderStorageRead";
        case Access::ShaderStorageWrite:
            return "ShaderStorageWrite";
        case Access::ShaderStorageReadWrite:
            return "ShaderStorageReadWrite";
        case Access::UniformRead:
            return "UniformRead";
        case Access::ColorAttachment:
            return "ColorAttachment";
        case Access::DepthStencilWrite:
            return "DepthStencilWrite";
        case Access::DepthStencilRead:
            return "DepthStencilRead";
        case Access::VertexBuffer:
            return "VertexBuffer";
        case Access::IndexBuffer:
            return "IndexBuffer";
        case Access::IndirectArgs:
            return "IndirectArgs";
        case Access::CopySrc:
            return "CopySrc";
        case Access::CopyDst:
            return "CopyDst";
        case Access::BlitSrc:
            return "BlitSrc";
        case Access::BlitDst:
            return "BlitDst";
        case Access::ResolveSrc:
            return "ResolveSrc";
        case Access::ResolveDst:
            return "ResolveDst";
        case Access::Clear:
            return "Clear";
        case Access::AccelStructBuildInput:
            return "AccelStructBuildInput";
        case Access::AccelStructWrite:
            return "AccelStructWrite";
        case Access::AccelStructRead:
            return "AccelStructRead";
        case Access::HostRead:
            return "HostRead";
        case Access::HostWrite:
            return "HostWrite";
        case Access::Present:
            return "Present";
        case Access::Count:
            break;
        }

        return "Unknown";
    }

    std::string_view ToString(PassType passType)
    {
        switch (passType)
        {
        case PassType::Graphics:
            return "Graphics";
        case PassType::Compute:
            return "Compute";
        case PassType::Raytracing:
            return "Raytracing";
        case PassType::Transfer:
            return "Transfer";
        case PassType::Count:
            break;
        }

        return "Unknown";
    }

    std::string ToString(ShaderStage s)
    {
        std::string stages;
        for (const StageName& entry : kStageNames) {
            if (HasAny(s & entry.stage)) {
                if (!stages.empty()) {
                    stages += " | ";
                }
                stages += entry.name;
            }
        }

        if (stages.empty()) {
            stages = "None";
        }

        return stages;
    }
}
