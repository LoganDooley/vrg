#pragma once

#include <vrg/graph.h>
#include <vrg/handle.h>
#include <vrg/resource.h>

// STD Includes
#include <vector>
#include <cstddef>

namespace vrg {
    template <typename HandleType>
    struct Barrier {
        HandleType resource;
        ResourceState before;
        ResourceState after;
        std::vector<PassHandle> srcPasses;
        std::vector<PassHandle> dstPasses;
    };

    using ImageBarrier = Barrier<ImageHandle>;
    using BufferBarrier = Barrier<BufferHandle>;

    struct Plan {
        std::size_t passCount = 0;
        
        std::vector<ImageBarrier> imageBarriers;
        std::vector<BufferBarrier> bufferBarriers;

        std::vector<ResourceState> finalImageStates;
        std::vector<ResourceState> finalBufferStates;
    };

    Plan Compile(const Graph& graph);
}