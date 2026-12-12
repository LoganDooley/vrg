#include <vrg/graph.h>
#include "check.h"
#include "access_traits.h"

// STD Includes
#include <cstdint>
#include <algorithm>
#include <utility>
#include <string>
#include <string_view>
#include <format>

namespace {
    enum class ResourceKind { 
        Image, Buffer
    };

    constexpr vrg::ShaderStage StagesInPass(vrg::PassType type) {
        using vrg::PassType;
        using vrg::ShaderStage;

        switch (type) {
        case PassType::Graphics:
            return ShaderStage::Vertex | ShaderStage::Fragment | ShaderStage::Task | ShaderStage::Mesh;
        case PassType::Compute:
            return ShaderStage::Compute;
        case PassType::Raytracing:
            return ShaderStage::RayTracing;
        case PassType::Transfer:
        case PassType::Count:
            break;
        }
        return ShaderStage::None;
    }

    void ValidateUsage(const vrg::Pass& pass, std::string_view resourceName, const vrg::Usage& usage, ResourceKind kind) {
        const vrg::detail::AccessTraits& traits = vrg::detail::GetAccessTraits(usage.access);

        const auto require = [&](bool condition, std::string_view problem) {
            if (condition) {
                return;
            }
            const std::string message = std::format("pass '{}', resource '{}', access {}: {}",
                pass.name, resourceName, vrg::ToString(usage.access), problem);
            vrg::detail::ReportError(message.c_str());
        };

        require(kind == ResourceKind::Image ? traits.appliesToImage : traits.appliesToBuffer, kind == ResourceKind::Image ? "cannot be used on an image" : "cannot be used on a buffer");

        require((traits.allowedPassTypes & vrg::detail::PassTypeBit(pass.type)) != 0, "is not allowed in this type of pass");

        if (traits.isShaderAccess) {
            require(vrg::HasAny(usage.stages), "is a shader access, so it must name a shader stage");
            require(!vrg::HasAny(usage.stages & ~StagesInPass(pass.type)), "names a shader stage that does not exist in this type of pass");
        } else {
            require(!vrg::HasAny(usage.stages), "is not a shader access, so it must not name a shader stage");
        }
    }
}

namespace vrg {
    PassBuilder &PassBuilder::UseImage(ImageHandle image, Usage usage)
    {
        m_graph->AddImageUse(m_pass, image, usage);
        return *this;
    }

    PassBuilder &PassBuilder::UseBuffer(BufferHandle buffer, Usage usage)
    {
        m_graph->AddBufferUse(m_pass, buffer, usage);
        return *this;
    }

    PassBuilder &PassBuilder::Record(RecordFunction record)
    {
        m_graph->SetRecord(m_pass, std::move(record));
        return *this;
    }

    ImageHandle Graph::ImportImage(ImportedImage image) {
        detail::Check(image.image != VK_NULL_HANDLE, "ImportImage: VkImage is null");

        detail::Check(image.range.aspectMask != 0, "ImportImage: aspectMask is 0");

        detail::Check(image.range.levelCount != 0 && image.range.layerCount != 0, "ImportImage: subresource range is empty");

        const bool alreadyImported = std::ranges::any_of(m_images, [&](const ImportedImage& existing) {
            return existing.image == image.image;
        });

        detail::Check(!alreadyImported, "ImportImage: VkImage was already imported");

        detail::Check(m_images.size() < ImageHandle::kInvalidIndex, "ImportImage: too many images");

        const auto index = static_cast<std::uint32_t>(m_images.size());
        m_images.push_back(std::move(image));
        return ImageHandle(index);
    }

    BufferHandle Graph::ImportBuffer(ImportedBuffer buffer) {
        detail::Check(buffer.buffer != VK_NULL_HANDLE, "ImportBuffer: VkBuffer is null");

        detail::Check(buffer.size != 0, "ImportBuffer: size is 0");

        const bool alreadyImported = std::ranges::any_of(m_buffers, [&](const ImportedBuffer& existing) {
            return existing.buffer == buffer.buffer;
        });

        detail::Check(!alreadyImported, "ImportBuffer: VkBuffer was already imported");

        detail::Check(m_buffers.size() < BufferHandle::kInvalidIndex, "ImportBuffer: too many buffers");
        
        const auto index = static_cast<std::uint32_t>(m_buffers.size());
        m_buffers.push_back(std::move(buffer));
        return BufferHandle(index);
    }

    const ImportedImage& Graph::GetImage(ImageHandle handle) const {
        detail::Check(handle.m_index < m_images.size(), "GetImage: invalid handle");
        return m_images[handle.m_index];
    }

    const ImportedBuffer& Graph::GetBuffer(BufferHandle handle) const {
        detail::Check(handle.m_index < m_buffers.size(), "GetBuffer: invalid handle");
        return m_buffers[handle.m_index];
    }

    PassBuilder Graph::AddPass(std::string name, PassType type)
    {
        detail::Check(!name.empty(), "AddPass: pass name is empty");

        const bool nameTaken = std::ranges::any_of(m_passes, [&](const Pass& existing) {
            return existing.name == name;
        });

        detail::Check(!nameTaken, "AddPass: a pass with this name already exists");

        detail::Check(m_passes.size() < PassHandle::kInvalidIndex, "AddPass: too many passes");
        
        const auto index = static_cast<std::uint32_t>(m_passes.size());
        m_passes.push_back(Pass{
            .name = std::move(name),
            .type = type,
            .images = {},
            .buffers = {},
            .record = {},
        });
        return PassBuilder(*this, PassHandle(index));
    }
    
    const Pass &Graph::GetPass(PassHandle handle) const
    {
        detail::Check(handle.m_index < m_passes.size(), "GetPass: invalid handle");
        return m_passes[handle.m_index];
    }

    PassHandle Graph::PassAt(std::size_t index) const
    {
        detail::Check(index < m_passes.size(), "PassAt: index out of range");
        return PassHandle(static_cast<std::uint32_t>(index));
    }

    void Graph::AddImageUse(PassHandle pass, ImageHandle image, Usage usage)
    {
        detail::Check(image.m_index < m_images.size(), "UseImage: invalid image handle");

        std::vector<ImageUse>& uses = m_passes[pass.m_index].images;
        const bool alreadyUsed = std::ranges::any_of(uses, [&](const ImageUse& existing) {
            return existing.image == image;
        });
        detail::Check(!alreadyUsed, "UseImage: image is already used by this pass");

        ValidateUsage(m_passes[pass.m_index], m_images[image.m_index].name, usage, ResourceKind::Image);

        uses.push_back(ImageUse {
            .image = image,
            .usage = usage,
        });
    }

    void Graph::AddBufferUse(PassHandle pass, BufferHandle buffer, Usage usage)
    {
        detail::Check(buffer.m_index < m_buffers.size(), "UseBuffer: invalid buffer handle");

        std::vector<BufferUse>& uses = m_passes[pass.m_index].buffers;
        const bool alreadyUsed = std::ranges::any_of(uses, [&](const BufferUse& existing) {
            return existing.buffer == buffer;
        });
        detail::Check(!alreadyUsed, "UseBuffer: buffer is already used by this pass");

        ValidateUsage(m_passes[pass.m_index], m_buffers[buffer.m_index].name, usage, ResourceKind::Buffer);

        uses.push_back(BufferUse {
            .buffer = buffer,
            .usage = usage,
        });
    }

    void Graph::SetRecord(PassHandle pass, RecordFunction record)
    {
        detail::Check(static_cast<bool>(record), "Record: function is empty");

        RecordFunction& current = m_passes[pass.m_index].record;
        detail::Check(!current, "Record: pass already has a record function");
        current = std::move(record);
    }
}
