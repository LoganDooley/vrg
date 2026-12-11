#include <vrg/graph.h>
#include "check.h"

// STD Includes
#include <cstdint>
#include <algorithm>
#include <utility>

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
        });
        return PassBuilder(*this, PassHandle(index));
    }
    
    const Pass &Graph::GetPass(PassHandle handle) const
    {
        detail::Check(handle.m_index < m_passes.size(), "GetPass: invalid handle");
        return m_passes[handle.m_index];
    }

    void Graph::AddImageUse(PassHandle pass, ImageHandle image, Usage usage)
    {
        detail::Check(image.m_index < m_images.size(), "UseImage: invalid image handle");

        std::vector<ImageUse>& uses = m_passes[pass.m_index].images;
        const bool alreadyUsed = std::ranges::any_of(uses, [&](const ImageUse& existing) {
            return existing.image == image;
        });
        detail::Check(!alreadyUsed, "UseImage: image is already used by this pass");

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

        uses.push_back(BufferUse {
            .buffer = buffer,
            .usage = usage,
        });
    }
}
