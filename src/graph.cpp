#include <vrg/graph.h>
#include "check.h"

// STD Includes
#include <cstdint>
#include <algorithm>
#include <utility>

namespace vrg {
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
}