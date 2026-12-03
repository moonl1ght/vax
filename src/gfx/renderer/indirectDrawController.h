#pragma once

#include "buffer.h"
#include "commandBuffer.h"
#include "descriptorRegistry.h"
#include "device.h"
#include "logger.h"
#include "shaderData.h"
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace vax::gfx {

class IndirectDrawController final {
  public:
    using IndirectDrawCommandBuffer = rhi::Buffer<VkDrawIndexedIndirectCommand>;
    using PerDrawDataBuffer = rhi::Buffer<PerDrawData>;
    using PerDrawDataBufferHandle = rhi::ShaderBufferHandle<PerDrawData>;

    struct DrawRange final {
        uint32_t start;
        uint32_t count;
    };

    explicit IndirectDrawController(const rhi::Device& device) noexcept
        : _device(device) {};

    ~IndirectDrawController() = default;

    void setup(uint32_t maxCommands, rhi::DescriptorRegistry& descriptorRegistry) noexcept;

    void prepareForDraw(uint32_t frameIndex) noexcept;

    void pushCommand(VkDrawIndexedIndirectCommand command, const PerDrawData& perDrawData) noexcept;

    template <typename Function> void addDrawRange(const std::string& name, Function function) noexcept {
        auto start = _commands.size();
        function();
        auto count = _commands.size() - start;
        _drawRanges[name] = DrawRange{.start = static_cast<uint32_t>(start), .count = static_cast<uint32_t>(count)};
    }

    void submitCommands(uint32_t frameIndex) noexcept;

    void drawRange(rhi::CommandBuffer& commandBuffer, uint32_t frameIndex, const std::string& name) noexcept;

    std::optional<DrawRange> getDrawRange(const std::string& name) const noexcept {
        if (auto it = _drawRanges.find(name); it != _drawRanges.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    StructuredBufferShaderHandle perDrawDataHandle(uint32_t frameIndex) const noexcept {
        return _perDrawDataBufferHandles[frameIndex]->first;
    }

    rhi::BufferStats getStats() const noexcept;

    void cleanup() noexcept;

  private:
    dev::Logger _logger = dev::Logger("IndirectDrawController");

    rhi::DescriptorRegistry* _descriptorRegistry = nullptr;

    std::reference_wrapper<const rhi::Device> _device;

    std::vector<VkDrawIndexedIndirectCommand> _commands;

    std::vector<PerDrawData> _perDrawData;

    std::vector<std::unique_ptr<IndirectDrawCommandBuffer>> _commandBuffers;

    std::vector<std::unique_ptr<PerDrawDataBufferHandle>> _perDrawDataBufferHandles;

    std::unordered_map<std::string, DrawRange> _drawRanges;

    uint32_t _maxCommands;

    std::vector<bool> _submitted;
};

} // namespace vax::gfx