#include <vrg/usage.h>
#include <vrg/handle.h>
#include <vrg/resource.h>
#include <vrg/graph.h>
#include <vrg/error.h>

// STD Includes
#include <cassert>
#include <type_traits>
#include <stdexcept>
#include <cstdint>
#include <string>
#include <utility>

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
        catch(const std::runtime_error& e)
        {
            return true;
        }
        return false;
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

int main() {
    ShaderStageTests();
    UsageTests();
    ToStringTests();
    HandleTests();
    GraphTests();
}