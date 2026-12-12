#pragma once

#include <cstdint>
#include <limits>

namespace vrg {
    class Graph;

    template <typename Tag>
    class Handle {
    public:
        constexpr Handle() noexcept = default;
        
        constexpr bool IsValid() const noexcept {
            return m_index != kInvalidIndex;
        }

        friend constexpr bool operator==(const Handle&, const Handle&) noexcept = default;

        constexpr std::uint32_t Index() const noexcept { 
            return m_index;
        }

    private:
        friend class Graph;

        static constexpr std::uint32_t kInvalidIndex = std::numeric_limits<std::uint32_t>::max();

        constexpr explicit Handle(std::uint32_t index) noexcept : m_index(index) {}

        std::uint32_t m_index = kInvalidIndex;
    };

    struct ImageTag;
    struct BufferTag;

    using ImageHandle = Handle<ImageTag>;
    using BufferHandle = Handle<BufferTag>;
}