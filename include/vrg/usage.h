#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace vrg {
    enum class Access : std::uint8_t {
        // Shader resource accesses: the stage comes from a ShaderStage mask
        ShaderSampledRead, ShaderStorageRead, ShaderStorageWrite, ShaderStorageReadWrite, UniformRead,
        // Fixed-function accesses: the stage is implied
        ColorAttachment, DepthStencilWrite, DepthStencilRead,
        VertexBuffer, IndexBuffer, IndirectArgs,
        CopySrc, CopyDst, BlitSrc, BlitDst, ResolveSrc, ResolveDst, Clear,
        AccelStructBuildInput, AccelStructWrite, AccelStructRead,
        HostRead, HostWrite,
        Present,
        Count
    };

    enum class ShaderStage : std::uint16_t {
        None = 0, 
        Vertex = 1 << 0,
        Fragment = 1 << 1,
        Compute = 1 << 2,
        Task = 1 << 3,
        Mesh = 1 << 4,
        RayTracing = 1 << 5,
        All = Vertex | Fragment | Compute | Task | Mesh | RayTracing,
    };

    constexpr ShaderStage operator|(ShaderStage a, ShaderStage b) noexcept {
        return ShaderStage(std::uint16_t(a) | std::uint16_t(b));
    }

    constexpr ShaderStage operator&(ShaderStage a, ShaderStage b) noexcept {
        return ShaderStage(std::uint16_t(a) & std::uint16_t(b));
    }

    constexpr ShaderStage operator~(ShaderStage a) noexcept {
        return ShaderStage(~std::uint16_t(a) & std::uint16_t(ShaderStage::All));
    }

    constexpr ShaderStage& operator|=(ShaderStage& a, ShaderStage b) noexcept {
        return a = a | b;
    }

    constexpr ShaderStage& operator&=(ShaderStage& a, ShaderStage b) noexcept {
        return a = a & b;
    }

    constexpr bool HasAny(ShaderStage s) noexcept {
        return s != ShaderStage::None;
    }

    enum class PassType : std::uint8_t {
        Graphics, Compute, Raytracing, Transfer, Count
    };

    // Fixed function accesses leave stages as None, since access implies the stage
    // Other accesses must specify shader stage they are used in, even for compute passes
    struct Usage {
        constexpr explicit Usage(Access a, ShaderStage s = ShaderStage::None) :
            access(a), stages(s) {}

        Access access;
        ShaderStage stages;
    };

    std::string_view ToString(Access access);
    std::string_view ToString(PassType passType);
    std::string ToString(ShaderStage s);
}