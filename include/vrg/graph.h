#pragma once

#include <vrg/handle.h>
#include <vrg/resource.h>
#include <vrg/usage.h>

// STD Includes
#include <cstddef>
#include <string>
#include <vector>
#include <functional>

namespace vrg {
    struct PassTag;
    using PassHandle = Handle<PassTag>;

    struct ImageUse {
        ImageHandle image;
        Usage usage;
    };

    struct BufferUse {
        BufferHandle buffer;
        Usage usage;
    };

    // Function for recording a pass's commands
    using RecordFunction = std::function<void(VkCommandBuffer)>;

    struct Pass {
        std::string name;
        PassType type;
        std::vector<ImageUse> images;
        std::vector<BufferUse> buffers;
        RecordFunction record;
    };

    class Graph;

    // Must outlive the graph
    class PassBuilder {
    public:
        PassBuilder& UseImage(ImageHandle image, Usage usage);
        PassBuilder& UseBuffer(BufferHandle buffer, Usage usage);

        PassHandle GetHandle() const noexcept {
            return m_pass;
        }

        PassBuilder& Record(RecordFunction record);

    private:
        friend class Graph;

        PassBuilder(Graph& graph, PassHandle pass) noexcept :
            m_graph(&graph), m_pass(pass) {}

        Graph* m_graph;
        PassHandle m_pass;
    };

    class Graph {
    public:
        ImageHandle ImportImage(ImportedImage image);
        BufferHandle ImportBuffer(ImportedBuffer buffer);

        const ImportedImage& GetImage(ImageHandle handle) const;
        const ImportedBuffer& GetBuffer(BufferHandle handle) const;

        PassBuilder AddPass(std::string name, PassType type);
        const Pass& GetPass(PassHandle handle) const;
        std::size_t PassCount() const noexcept {
            return m_passes.size();
        }

        const std::vector<ImportedImage>& Images() const noexcept { 
            return m_images; 
        }

        const std::vector<ImportedBuffer>& Buffers() const noexcept { 
            return m_buffers; 
        }

        PassHandle PassAt(std::size_t index) const;

    private:
        friend class PassBuilder;

        void AddImageUse(PassHandle pass, ImageHandle image, Usage usage);
        void AddBufferUse(PassHandle pass, BufferHandle buffer, Usage usage);

        void SetRecord(PassHandle pass, RecordFunction record);

        std::vector<Pass> m_passes;
        std::vector<ImportedImage> m_images;
        std::vector<ImportedBuffer> m_buffers;
    };
}