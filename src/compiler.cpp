#include <vrg/compiler.h>
#include "access_traits.h"

// STD Includes
#include <cstddef>
#include <optional>
#include <utility>

namespace {
    using vrg::Barrier;
    using vrg::PassHandle;
    using vrg::ResourceState;
    using vrg::detail::WriteBits;

    struct TrackedResource {
        ResourceState state;
        bool needsSync;
        std::vector<PassHandle> users;
        std::optional<std::size_t> barrier;
    };

    TrackedResource StartTracking(const ResourceState& initialState) {
        return TrackedResource {
            .state = initialState,
            .needsSync = initialState.stages != VK_PIPELINE_STAGE_2_NONE,
            .users = {},
            .barrier = std::nullopt,
        };
    }

    ResourceState WithoutLayout(ResourceState state) {
        state.layout = VK_IMAGE_LAYOUT_UNDEFINED;
        return state;
    }

    bool Covers(const ResourceState& state, const ResourceState& needed) {
        return (needed.stages & ~state.stages) == 0 && (needed.access & ~state.access) == 0;
    }

    template <typename HandleType>
    void TrackUse(std::vector<Barrier<HandleType>>& barriers, TrackedResource& tracked, HandleType resource, PassHandle pass, const ResourceState& needed) {
        const auto addBarrier = [&] {
            barriers.push_back(Barrier<HandleType> {
                .resource = resource,
                .before = {
                    .stages = tracked.state.stages,
                    .access = WriteBits(tracked.state.access),
                    .layout = tracked.state.layout,
                },
                .after = needed,
                .srcPasses = tracked.users,
                .dstPasses = {pass},
            });

            tracked.barrier = barriers.size() - 1;
            tracked.needsSync = true;
        };

        const bool layoutChanges = tracked.state.layout != needed.layout;
        const bool bothRead = WriteBits(tracked.state.access) == 0 && WriteBits(needed.access) == 0;

        if (bothRead && !layoutChanges) {
            if (tracked.barrier) {
                Barrier<HandleType>& barrier = barriers[*tracked.barrier];
                barrier.after.stages |= needed.stages;
                barrier.after.access |= needed.access;
                barrier.dstPasses.push_back(pass);
            } else if (tracked.needsSync && !Covers(tracked.state, needed)) {
                addBarrier();
            }
            tracked.state.stages |= needed.stages;
            tracked.state.access |= needed.access;
            tracked.users.push_back(pass);
            return;
        }

        if (layoutChanges || tracked.state.stages != VK_PIPELINE_STAGE_2_NONE) {
            addBarrier();
        } else {
            tracked.barrier = std::nullopt;
        }
        tracked.state = needed;
        tracked.needsSync = true;
        tracked.users = {pass};
    }
}

namespace vrg {
    Plan Compile(const Graph& graph) {
        std::vector<TrackedResource> images;
        for (const ImportedImage& image : graph.Images()) {
            images.push_back(StartTracking(image.initialState));
        }

        std::vector<TrackedResource> buffers;
        for (const ImportedBuffer& buffer : graph.Buffers()) {
            buffers.push_back(StartTracking(WithoutLayout(buffer.initialState)));
        }

        Plan plan;
        plan.passCount = graph.PassCount();
        for (std::size_t i = 0; i < graph.PassCount(); i++) {
            const PassHandle handle = graph.PassAt(i);
            const Pass& pass = graph.GetPass(handle);

            for (const ImageUse& use : pass.images) {
                TrackUse(plan.imageBarriers, images[use.image.Index()], use.image, handle, detail::Resolve(use.usage));
            }

            for (const BufferUse& use : pass.buffers) {
                TrackUse(plan.bufferBarriers, buffers[use.buffer.Index()], use.buffer, handle, WithoutLayout(detail::Resolve(use.usage)));
            }
        }

        for (const TrackedResource& image : images) {
            plan.finalImageStates.push_back(image.state);
        }
        for (const TrackedResource& buffer : buffers) {
            plan.finalBufferStates.push_back(buffer.state);
        }
        return plan;
    }
}