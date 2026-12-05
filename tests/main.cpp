#include <vrg/usage.h>

// STD Includes
#include <cassert>
#include <type_traits>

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

int main() {
    ShaderStageTests();
    UsageTests();
    ToStringTests();
}