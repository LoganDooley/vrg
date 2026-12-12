#include <vrg/usage.h>
#include <vrg/handle.h>
#include <vrg/resource.h>
#include <vrg/graph.h>
#include <vrg/error.h>
#include <vrg/compiler.h>
#include <vrg/executor.h>
#include "access_traits.h"

// STD Includes
#include <cassert>
#include <type_traits>
#include <stdexcept>
#include <cstdint>
#include <string>
#include <utility>
#include <format>
#include <vector>

using namespace vrg;

namespace {
    constexpr ShaderStage ShaderStageCompoundOr() {
        ShaderStage s = ShaderStage::None;
        s |= ShaderStage::Vertex;
        s |= ShaderStage::Fragment;
        return s;
    }

    constexpr ShaderStage ShaderStageCompoundAnd() {
        ShaderStage s = ShaderStage::Vertex;
        s &= ShaderStage::Vertex;
        s &= ShaderStage::Fragment;
        return s;
    }

    void Throw(const char* message) {
        throw std::runtime_error(message);
    }

    template <typename F>
    bool Fails(F&& f) {
        try
        {
            f();
        }
        catch(const std::runtime_error&)
        {
            return true;
        }
        return false;
    }

    template <typename F>
    std::string ErrorFrom(F&& f) {
        try {
            f();
        } catch (const std::runtime_error& error) {
            return error.what();
        }
        return "";
    }

    VkImage FakeImage(std::uintptr_t value) {
        return reinterpret_cast<VkImage>(value);
    }

    VkBuffer FakeBuffer(std::uintptr_t value) {
        return reinterpret_cast<VkBuffer>(value);
    }

    ImportedImage MakeImage(std::string name, std::uintptr_t value) {
        return ImportedImage {
            .name = std::move(name),
            .image = FakeImage(value),
            .range = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };
    }

    ImportedBuffer MakeBuffer(std::string name, std::uintptr_t value) {
        return ImportedBuffer {
            .name = std::move(name),
            .buffer = FakeBuffer(value),
        };
    }

    std::vector<std::string> g_events;
    std::vector<VkImageMemoryBarrier2> g_imageBarriers;
    std::vector<VkBufferMemoryBarrier2> g_bufferBarriers;

    VKAPI_ATTR void VKAPI_CALL FakePipelineBarrier2(VkCommandBuffer, const VkDependencyInfo* info) {
        g_events.push_back(std::format("barriers: {} image, {} buffer", info->imageMemoryBarrierCount, info->bufferMemoryBarrierCount));
        g_imageBarriers.insert(g_imageBarriers.end(), info->pImageMemoryBarriers, info->pImageMemoryBarriers + info->imageMemoryBarrierCount);
        g_bufferBarriers.insert(g_bufferBarriers.end(), info->pBufferMemoryBarriers, info->pBufferMemoryBarriers + info->bufferMemoryBarrierCount);
    }

    VKAPI_ATTR void VKAPI_CALL FakeBeginLabel(VkCommandBuffer, const VkDebugUtilsLabelEXT* label) {
        g_events.push_back(std::format("begin {}", label->pLabelName));
    }

    VKAPI_ATTR void VKAPI_CALL FakeEndLabel(VkCommandBuffer) {
        g_events.push_back("end");
    }
}

void ShaderStageTests() {
    static_assert(~ShaderStage::All == ShaderStage::None);
    static_assert(~ShaderStage::None == ShaderStage::All);

    static_assert(((ShaderStage::Vertex | ShaderStage::Fragment) & ShaderStage::Vertex) == ShaderStage::Vertex);
    static_assert(((ShaderStage::Vertex | ShaderStage::Fragment) & ShaderStage::Fragment) == ShaderStage::Fragment);
    
    static_assert((~ShaderStage::Vertex & ShaderStage::Vertex) == ShaderStage::None);
    static_assert((~ShaderStage::Vertex & ShaderStage::Fragment) == ShaderStage::Fragment);

    static_assert(HasAny(ShaderStage::Vertex));
    static_assert(!HasAny(ShaderStage::None));

    static_assert(ShaderStageCompoundOr() == (ShaderStage::Vertex | ShaderStage::Fragment));
    static_assert(ShaderStageCompoundAnd() == ShaderStage::None);
}

void UsageTests() {
    static_assert(!std::is_default_constructible_v<Usage>);
    static_assert(!std::is_convertible_v<Access, Usage>);
    static_assert(!std::is_convertible_v<ShaderStage, Usage>);
    static_assert(std::is_constructible_v<Usage, Access>);
    static_assert(std::is_constructible_v<Usage, Access, ShaderStage>);
}

void ToStringTests() {
    assert(ToString(ShaderStage::None) == "None");
    assert(ToString(ShaderStage::Vertex) == "Vertex");
    assert(ToString(ShaderStage::Vertex | ShaderStage::Fragment) == "Vertex | Fragment");
    assert(ToString(ShaderStage::Fragment | ShaderStage::Vertex) == "Vertex | Fragment");
    assert(ToString(ShaderStage::All) == "Vertex | Fragment | Compute | Task | Mesh | RayTracing");

    assert(ToString(Access::ShaderSampledRead) == "ShaderSampledRead");
    assert(ToString(Access::Present) == "Present");
    assert(ToString(Access::Count) == "Unknown");

    assert(ToString(PassType::Compute) == "Compute");
    assert(ToString(PassType::Graphics) == "Graphics");
    assert(ToString(PassType::Count) == "Unknown");
}

void HandleTests() {
    static_assert(!std::is_convertible_v<ImageHandle, BufferHandle>);
    static_assert(!std::is_convertible_v<BufferHandle, ImageHandle>);
    static_assert(!std::is_constructible_v<ImageHandle, std::uint32_t>);
    static_assert(!std::is_convertible_v<ImageHandle, std::uint32_t>);
    static_assert(!ImageHandle{}.IsValid());
    static_assert(ImageHandle{} == ImageHandle{});
}

void GraphTests() {
    SetErrorHandler(Throw);

    Graph graph;

    const ImageHandle a = graph.ImportImage(MakeImage("A", 1));
    const ImageHandle s = graph.ImportImage(MakeImage("Swapchain", 2));
    assert(a.IsValid() && s.IsValid());
    assert(a != s);

    assert(graph.GetImage(a).name == "A");
    assert(graph.GetImage(s).image == FakeImage(2));

    const BufferHandle b = graph.ImportBuffer(MakeBuffer("Buffer", 3));
    assert(graph.GetBuffer(b).name == "Buffer");

    assert(Fails([&] {
        graph.GetImage(ImageHandle{});
    }));
    assert(Fails([&] {
        graph.GetBuffer(BufferHandle{});
    }));
    assert(Fails([&] { 
        graph.ImportImage(MakeImage("Duplicate", 1)); 
    }));
    assert(Fails([&] { 
        graph.ImportImage(MakeImage("Null", 0)); 
    }));
    assert(Fails([&] { 
        graph.ImportBuffer(ImportedBuffer{.name = "Null"}); 
    }));

    SetErrorHandler(nullptr);
}

void PassTests() {
    SetErrorHandler(Throw);

    Graph graph;
    const ImageHandle a = graph.ImportImage(MakeImage("A", 1));
    const ImageHandle swapchain = graph.ImportImage(MakeImage("Swapchain", 2));

    // Test frame: Render into A, Post-process A into swapchain, then present
    const PassHandle render = graph.AddPass("Render", PassType::Graphics)
        .UseImage(a, Usage{Access::ColorAttachment})
        .GetHandle();

    const PassHandle post = graph.AddPass("Post", PassType::Compute)
        .UseImage(a, Usage{Access::ShaderSampledRead, ShaderStage::Compute})
        .UseImage(swapchain, Usage{Access::ShaderStorageWrite, ShaderStage::Compute})
        .GetHandle();

    const PassHandle present = graph.AddPass("Present", PassType::Graphics)
        .UseImage(swapchain, Usage{Access::Present})
        .GetHandle();

    assert(graph.PassCount() == 3);
    assert(render != post && post != present && render != present);

    const Pass& postPass = graph.GetPass(post);
    assert(postPass.name == "Post");
    assert(postPass.type == PassType::Compute);
    assert(postPass.images.size() == 2);
    assert(postPass.images[0].image == a);
    assert(postPass.images[0].usage.access == Access::ShaderSampledRead);
    assert(postPass.images[0].usage.stages == ShaderStage::Compute);
    assert(postPass.images[1].image == swapchain);
    assert(postPass.images[1].usage.access == Access::ShaderStorageWrite);
    assert(postPass.buffers.empty());

    assert(graph.GetPass(render).images[0].usage.access == Access::ColorAttachment);
    assert(graph.GetPass(present).images[0].usage.access == Access::Present);

    assert(Fails([&] { 
        graph.AddPass("", PassType::Compute); 
    }));
    assert(Fails([&] { 
        graph.AddPass("Render", PassType::Compute);
    }));
    assert(Fails([&] { 
        graph.GetPass(PassHandle{}); 
    }));
    assert(Fails([&] {
        graph.AddPass("UsesATwice", PassType::Compute)
            .UseImage(a, Usage{Access::ShaderStorageRead, ShaderStage::Compute})
            .UseImage(a, Usage{Access::ShaderStorageWrite, ShaderStage::Compute});
    }));
    assert(Fails([&] {
        graph.AddPass("NullImage", PassType::Compute)
            .UseImage(ImageHandle{}, Usage{Access::ShaderStorageRead, ShaderStage::Compute});
    }));

    SetErrorHandler(nullptr);
}

void AccessTraitsTests() {
    using namespace vrg::detail;

    for (std::size_t i = 0; i < static_cast<std::size_t>(Access::Count); i++) {
        const auto access = static_cast<Access>(i);
        const AccessTraits& traits = GetAccessTraits(access);

        assert(traits.access == access);
        assert(traits.appliesToImage || traits.appliesToBuffer);
        assert(traits.allowedPassTypes != 0);

        if (traits.isShaderAccess) {
            assert(traits.fixedStages == VK_PIPELINE_STAGE_2_NONE);
        } else if (access != Access::Present) {
            assert(traits.fixedStages != VK_PIPELINE_STAGE_2_NONE);
        }

        if (!traits.appliesToImage) {
            assert(traits.layout == VK_IMAGE_LAYOUT_UNDEFINED);
        }

        constexpr VkAccessFlags2 kWriteBits =
            VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT |
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT |
            VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR | VK_ACCESS_2_HOST_WRITE_BIT;
        assert(traits.isWrite == ((traits.accessMask & kWriteBits) != 0));
    }

    assert(ToPipelineStages(ShaderStage::None) == VK_PIPELINE_STAGE_2_NONE);
    assert(ToPipelineStages(ShaderStage::Compute) == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    assert(ToPipelineStages(ShaderStage::Vertex | ShaderStage::Fragment) == (VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT));

    const ResourceState render = Resolve(Usage{Access::ColorAttachment});
    assert(render.stages == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);
    assert(render.access == (VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT));
    assert(render.layout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

    const ResourceState post = Resolve(Usage{Access::ShaderSampledRead, ShaderStage::Compute});
    assert(post.stages == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    assert(post.access == VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    assert(post.layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    const ResourceState fragment = Resolve(Usage{Access::ShaderSampledRead, ShaderStage::Fragment});
    assert(fragment.stages == VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
    assert(fragment.access == post.access && fragment.layout == post.layout);

    const ResourceState present = Resolve(Usage{Access::Present});
    assert(present.stages == VK_PIPELINE_STAGE_2_NONE);
    assert(present.access == VK_ACCESS_2_NONE);
    assert(present.layout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
}

void UsageValidationTests() {
    SetErrorHandler(Throw);

    Graph graph;
    const ImageHandle image = graph.ImportImage(MakeImage("Image", 1));
    const BufferHandle buffer = graph.ImportBuffer(MakeBuffer("Buffer", 2));

    int passCount = 0;
    const auto tryImage = [&](PassType type, Usage usage) {
        return ErrorFrom([&] {
            graph.AddPass("Pass" + std::to_string(passCount++), type).UseImage(image, usage);
        });
    };

    const auto tryBuffer = [&](PassType type, Usage usage) {
        return ErrorFrom([&] {
            graph.AddPass("Pass" + std::to_string(passCount++), type).UseBuffer(buffer, usage);
        });
    };

    const auto contains = [](const std::string& text, const char* substring) {
        return text.find(substring) != std::string::npos;
    };

    assert(tryImage(PassType::Graphics, Usage{Access::ColorAttachment}).empty());
    assert(tryImage(PassType::Compute, Usage{Access::ShaderStorageWrite, ShaderStage::Compute}).empty());
    assert(tryImage(PassType::Transfer, Usage{Access::CopyDst}).empty());
    assert(tryBuffer(PassType::Graphics, Usage{Access::UniformRead, ShaderStage::Vertex | ShaderStage::Fragment}).empty());
    assert(tryBuffer(PassType::Raytracing, Usage{Access::AccelStructRead, ShaderStage::RayTracing}).empty());

    assert(contains(tryBuffer(PassType::Graphics, Usage{Access::ColorAttachment}), "on a buffer"));
    assert(contains(tryImage(PassType::Graphics, Usage{Access::VertexBuffer}), "on an image"));

    assert(contains(tryImage(PassType::Compute, Usage{Access::ColorAttachment}), "type of pass"));

    assert(contains(tryImage(PassType::Compute, Usage{Access::ShaderSampledRead}), "must name"));
    assert(contains(tryImage(PassType::Transfer, Usage{Access::CopySrc, ShaderStage::Compute}), "must not name"));

    assert(contains(tryImage(PassType::Compute, Usage{Access::ShaderSampledRead, ShaderStage::Fragment}), "does not exist"));
    assert(contains(tryImage(PassType::Graphics, Usage{Access::ShaderSampledRead, ShaderStage::Fragment | ShaderStage::Compute}), "does not exist"));

    const std::string message = ErrorFrom([&] {
        graph.AddPass("Blur", PassType::Compute).UseImage(image, Usage{Access::ColorAttachment});
    });
    assert(contains(message, "'Blur'") && contains(message, "'Image'") && contains(message, "ColorAttachment"));

    SetErrorHandler(nullptr);
}

void CompilerFrameTests() {
    Graph graph;
    const ImageHandle a = graph.ImportImage(MakeImage("A", 1));

    // Start with an image used by a compute shader previously
    ImportedImage swapchainImport = MakeImage("Swapchain", 2);
    swapchainImport.initialState.stages = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    const ImageHandle swapchain = graph.ImportImage(swapchainImport);

    // Render into a, then post process into swapchain, then present
    const PassHandle render = graph.AddPass("Render", PassType::Graphics)
        .UseImage(a, Usage{Access::ColorAttachment})
        .GetHandle();
    const PassHandle post = graph.AddPass("Post", PassType::Compute)
        .UseImage(a, Usage{Access::ShaderSampledRead, ShaderStage::Compute})
        .UseImage(swapchain, Usage{Access::ShaderStorageWrite, ShaderStage::Compute})
        .GetHandle();
    const PassHandle present = graph.AddPass("Present", PassType::Graphics)
        .UseImage(swapchain, Usage{Access::Present})
        .GetHandle();

    const Plan plan = Compile(graph);
    assert(plan.imageBarriers.size() == 4);
    assert(plan.bufferBarriers.empty());

    const ImageBarrier& first = plan.imageBarriers[0];
    assert(first.resource == a && first.dstPasses.front() == render);
    assert(first.before.stages == VK_PIPELINE_STAGE_2_NONE);
    assert(first.srcPasses.empty());

    const ImageBarrier& renderToPost = plan.imageBarriers[1];
    assert(renderToPost.resource == a);
    assert(renderToPost.srcPasses == std::vector{render} && renderToPost.dstPasses == std::vector{post});
    assert(renderToPost.before.stages == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);
    assert(renderToPost.before.access == VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    assert(renderToPost.before.layout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    assert(renderToPost.after.stages == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    assert(renderToPost.after.access == VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    assert(renderToPost.after.layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    const ImageBarrier& acquire = plan.imageBarriers[2];
    assert(acquire.resource == swapchain && acquire.dstPasses.front() == post);
    assert(acquire.before.stages == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    assert(acquire.before.access == VK_ACCESS_2_NONE);

    const ImageBarrier& toPresent = plan.imageBarriers[3];
    assert(toPresent.dstPasses.front() == present);
    assert(toPresent.before.access == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    assert(toPresent.after.stages == VK_PIPELINE_STAGE_2_NONE);

    assert(plan.finalImageStates[swapchain.Index()].layout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
}

void CompilerMergeTests() {
    Graph graph;
    const ImageHandle x = graph.ImportImage(MakeImage("X", 1));

    const PassHandle upload = graph.AddPass("Upload", PassType::Transfer)
        .UseImage(x, Usage{Access::CopyDst}).GetHandle();
    const PassHandle draw = graph.AddPass("Draw", PassType::Graphics)
        .UseImage(x, Usage{Access::ShaderSampledRead, ShaderStage::Fragment}).GetHandle();
    const PassHandle blur = graph.AddPass("Blur", PassType::Compute)
        .UseImage(x, Usage{Access::ShaderSampledRead, ShaderStage::Compute}).GetHandle();
    const PassHandle readback = graph.AddPass("Readback", PassType::Transfer)
        .UseImage(x, Usage{Access::CopySrc}).GetHandle();
    graph.AddPass("Write", PassType::Compute)
        .UseImage(x, Usage{Access::ShaderStorageWrite, ShaderStage::Compute});

    const Plan plan = Compile(graph);
    assert(plan.imageBarriers.size() == 4);

    constexpr VkPipelineStageFlags2 kBothReaders =
        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;

    // Two reading passes of the same resource should be merged
    const ImageBarrier& toReaders = plan.imageBarriers[1];
    assert(toReaders.srcPasses == std::vector{upload});
    assert((toReaders.dstPasses == std::vector{draw, blur}));
    assert(toReaders.after.stages == kBothReaders);

    // Layout change should wait for both readers
    const ImageBarrier& toReadback = plan.imageBarriers[2];
    assert(toReadback.dstPasses.front() == readback);
    assert((toReadback.srcPasses == std::vector{draw, blur}));
    assert(toReadback.before.stages == kBothReaders);
    assert(toReadback.before.access == VK_ACCESS_2_NONE);
}

void CompilerBufferTests() {
    const Usage vertexRead{Access::UniformRead, ShaderStage::Vertex};
    const Usage computeRead{Access::UniformRead, ShaderStage::Compute};
    const Usage computeWrite{Access::ShaderStorageWrite, ShaderStage::Compute};

    // Case: Nothing touched the buffer before. Reads need no barrier, but a later write waits for them.
    {
        Graph graph;
        const BufferHandle buffer = graph.ImportBuffer(MakeBuffer("Buffer", 1));
        graph.AddPass("ReadA", PassType::Graphics).UseBuffer(buffer, vertexRead);
        graph.AddPass("ReadB", PassType::Compute).UseBuffer(buffer, computeRead);
        assert(Compile(graph).bufferBarriers.empty());

        graph.AddPass("Write", PassType::Compute).UseBuffer(buffer, computeWrite);
        const Plan plan = Compile(graph);
        assert(plan.bufferBarriers.size() == 1);
        assert(plan.bufferBarriers[0].srcPasses.size() == 2);
        assert(plan.bufferBarriers[0].before.access == VK_ACCESS_2_NONE);
    }

    // Case: Two writes in a row. Needs a barrier, even with the same access and stage.
    {
        Graph graph;
        const BufferHandle buffer = graph.ImportBuffer(MakeBuffer("Buffer", 1));
        graph.AddPass("WriteA", PassType::Compute).UseBuffer(buffer, computeWrite);
        graph.AddPass("WriteB", PassType::Compute).UseBuffer(buffer, computeWrite);
        assert(Compile(graph).bufferBarriers.size() == 1);
    }

    // Case: Last frame read it in the vertex shader. Reading there again is free, but compute is not.
    {
        ImportedBuffer import = MakeBuffer("Buffer", 1);
        import.initialState = {
            .stages = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
            .access = VK_ACCESS_2_UNIFORM_READ_BIT,
        };
        Graph graph;
        const BufferHandle buffer = graph.ImportBuffer(import);
        graph.AddPass("ReadA", PassType::Graphics).UseBuffer(buffer, vertexRead);
        assert(Compile(graph).bufferBarriers.empty());

        graph.AddPass("ReadB", PassType::Compute).UseBuffer(buffer, computeRead);
        const Plan plan = Compile(graph);
        assert(plan.bufferBarriers.size() == 1);
        assert(plan.finalBufferStates[buffer.Index()].stages ==
            (VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT));
    }
}

void ExecutorTests() {
    const VkCommandBuffer cmd = reinterpret_cast<VkCommandBuffer>(std::uintptr_t{1});

    Graph graph;
    const ImageHandle image = graph.ImportImage(MakeImage("Image", 1));
    ImportedBuffer bufferImport = MakeBuffer("Buffer", 2);
    bufferImport.offset = 64;
    bufferImport.size = 256;
    const BufferHandle buffer = graph.ImportBuffer(bufferImport);

    graph.AddPass("Write", PassType::Compute)
        .UseImage(image, Usage{Access::ShaderStorageWrite, ShaderStage::Compute})
        .UseBuffer(buffer, Usage{Access::ShaderStorageWrite, ShaderStage::Compute})
        .Record([&](VkCommandBuffer passCmd) {
            assert(passCmd == cmd);
            g_events.push_back("Write");
        });
    graph.AddPass("Unrelated", PassType::Compute)
        .Record([](VkCommandBuffer) { g_events.push_back("Unrelated"); });
    graph.AddPass("Read", PassType::Compute)
        .UseImage(image, Usage{Access::ShaderSampledRead, ShaderStage::Compute})
        .UseBuffer(buffer, Usage{Access::UniformRead, ShaderStage::Compute})
        .Record([](VkCommandBuffer) { 
            g_events.push_back("Read"); 
        });
    graph.AddPass("Present", PassType::Graphics)
        .UseImage(image, Usage{Access::Present});

    const Plan plan = Compile(graph);
    g_events.clear();
    g_imageBarriers.clear();
    g_bufferBarriers.clear();
    Execute(graph, plan, cmd, {.cmdPipelineBarrier2 = FakePipelineBarrier2});

    const std::vector<std::string> expected = {
        "barriers: 1 image, 0 buffer", "Write",
        "Unrelated",
        "barriers: 1 image, 1 buffer", "Read",
        "barriers: 1 image, 0 buffer",
    };
    assert(g_events == expected);

    // Check image barrier setting
    const VkImageMemoryBarrier2& imageBarrier = g_imageBarriers[1];
    assert(imageBarrier.sType == VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2);
    assert(imageBarrier.srcStageMask == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    assert(imageBarrier.srcAccessMask == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    assert(imageBarrier.dstStageMask == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    assert(imageBarrier.dstAccessMask == VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    assert(imageBarrier.oldLayout == VK_IMAGE_LAYOUT_GENERAL);
    assert(imageBarrier.newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    assert(imageBarrier.srcQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
    assert(imageBarrier.dstQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
    assert(imageBarrier.image == FakeImage(1));
    assert(imageBarrier.subresourceRange.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT);

    // Check buffer barrier setting
    const VkBufferMemoryBarrier2& bufferBarrier = g_bufferBarriers[0];
    assert(bufferBarrier.sType == VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2);
    assert(bufferBarrier.srcAccessMask == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    assert(bufferBarrier.dstAccessMask == VK_ACCESS_2_UNIFORM_READ_BIT);
    assert(bufferBarrier.srcQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
    assert(bufferBarrier.dstQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
    assert(bufferBarrier.buffer == FakeBuffer(2));
    assert(bufferBarrier.offset == 64 && bufferBarrier.size == 256);

    SetErrorHandler(Throw);
    assert(Fails([&] {
        Execute(graph, plan, VK_NULL_HANDLE, {.cmdPipelineBarrier2 = FakePipelineBarrier2});
    }));
    assert(Fails([&] {
        Execute(graph, plan, cmd, {});
    }));
    assert(Fails([&] {
        graph.AddPass("Empty", PassType::Compute).Record({});
    }));
    assert(Fails([&] {
        Execute(graph, plan, cmd, {.cmdPipelineBarrier2 = FakePipelineBarrier2});
    }));
    assert(Fails([&] {
        graph.AddPass("Dupe", PassType::Compute).Record([](VkCommandBuffer){}).Record([](VkCommandBuffer){});
    }));
    SetErrorHandler(nullptr);
}

void ExecutorLabelTests() {
    const VkCommandBuffer cmd = reinterpret_cast<VkCommandBuffer>(std::uintptr_t{1});

    Graph graph;
    const ImageHandle image = graph.ImportImage(MakeImage("Image", 1));
    graph.AddPass("Write", PassType::Compute)
        .UseImage(image, Usage{Access::ShaderStorageWrite, ShaderStage::Compute})
        .Record([](VkCommandBuffer) { g_events.push_back("Write"); });
    graph.AddPass("Present", PassType::Graphics)
        .UseImage(image, Usage{Access::Present});
    const Plan plan = Compile(graph);

    g_events.clear();
    Execute(graph, plan, cmd, {
        .cmdPipelineBarrier2 = FakePipelineBarrier2,
        .cmdBeginDebugUtilsLabel = FakeBeginLabel,
        .cmdEndDebugUtilsLabel = FakeEndLabel,
    });

    const std::vector<std::string> expected = {
        "begin Write", "barriers: 1 image, 0 buffer", "Write", "end",
        "begin Present", "barriers: 1 image, 0 buffer", "end",
    };
    assert(g_events == expected);

    // Must have both begin and end label fn pointers
    SetErrorHandler(Throw);
    assert(Fails([&] {
        Execute(graph, plan, cmd, {
            .cmdPipelineBarrier2 = FakePipelineBarrier2,
            .cmdBeginDebugUtilsLabel = FakeBeginLabel,
        });
    }));
    SetErrorHandler(nullptr);
}

int main() {
    ShaderStageTests();
    UsageTests();
    ToStringTests();
    HandleTests();
    GraphTests();
    PassTests();
    AccessTraitsTests();
    UsageValidationTests();
    CompilerFrameTests();
    CompilerMergeTests();
    CompilerBufferTests();
    ExecutorTests();
    ExecutorLabelTests();
}