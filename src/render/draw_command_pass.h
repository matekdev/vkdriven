#pragma once

#include <volk.h>

#include "vk/buffer.h"
#include "vk/compute_pipeline.h"
#include "vk/frame_resources.h"

#include <array>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>

class Allocator;
class Device;
class PipelineCache;
class Scene;
class ShaderCompiler;

// Must match DrawCommandConstants in shaders/draw_commands.slang.
struct DrawCommandConstants
{
    VkDeviceAddress draws;
    VkDeviceAddress primitives;
    VkDeviceAddress commands;
    uint32_t drawCount;
};

// Writes one VkDrawIndexedIndirectCommand per scene draw on the GPU, for the graphics passes to draw with
// vkCmdDrawIndexedIndirect. Each frame in flight has its own command buffer, so a frame never overwrites
// commands an earlier frame is still drawing with.
// Throws std::runtime_error from the constructor if the shader fails to compile.
class DrawCommandPass
{
  public:
    DrawCommandPass(const Device& device, const Allocator& allocator, const ShaderCompiler& shaderCompiler,
                    const PipelineCache& pipelineCache, std::filesystem::path shaderPath, const Scene& scene);

    // Keeps the current pipeline if the shader fails to compile.
    void reloadShaders();

    // Leaves the frame's commands ready to be read by indirect draws.
    void record(VkCommandBuffer cb, const Scene& scene, uint32_t frameIndex) const;

    [[nodiscard]] VkBuffer commands(uint32_t frameIndex) const
    {
        return commands_[frameIndex].handle();
    }

  private:
    [[nodiscard]] std::expected<ComputePipeline, std::string> build() const;

    const Device& device_;
    const ShaderCompiler& shaderCompiler_;
    const PipelineCache& pipelineCache_;
    std::filesystem::path shaderPath_;
    ComputePipeline pipeline_;
    std::array<Buffer, FrameResources::maxFramesInFlight> commands_;
};
