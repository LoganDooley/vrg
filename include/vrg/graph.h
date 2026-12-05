#pragma once

#include <vrg/handle.h>
#include <vrg/resource.h>

#include <vector>

namespace vrg {
    class Graph {
    public:
        ImageHandle ImportImage(ImportedImage image);
        BufferHandle ImportBuffer(ImportedBuffer buffer);

        const ImportedImage& GetImage(ImageHandle handle) const;
        const ImportedBuffer& GetBuffer(BufferHandle handle) const;

    private:
        std::vector<ImportedImage> m_images;
        std::vector<ImportedBuffer> m_buffers;
    };
}