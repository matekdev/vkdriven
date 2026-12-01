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

struct CullingSettings
{
    // Keeps culling against the frustum from when it was frozen, so you can fly out and see what's culled.
    bool freeze{false};
};

// Must match DrawCommandConstants in shaders/draw_commands.slang.
struct DrawCommandConstants
{
    VkDeviceAddress frame;
    VkDeviceAddress draws;
    VkDeviceAddress primitives;
    VkDeviceAddress transforms;
    VkDeviceAddress cameraCommands;
    VkDeviceAddress shadowCommands;
    uint32_t drawCount;
};

// Writes the indirect draw commands for the scene on the GPU, one VkDrawIndexedIndirectCommand per draw:
// a list for the camera passes with draws outside the frustum culled, and a full list for the shadow passes.
// Each frame in flight has its own lists, so a frame never overwrites commands an earlier frame is still drawing.
// Throws std::runtime_error from the constructor if the shader fails to compile.
class DrawCommandPass
{
  public:
    DrawCommandPass(const Device& device, const Allocator& allocator, const ShaderCompiler& shaderCompiler,
                    const PipelineCache& pipelineCache, std::filesystem::path shaderPath, const Scene& scene);

    // Keeps the current pipeline if the shader fails to compile.
    void reloadShaders();

    // Leaves the frame's commands ready to be read by indirect draws.
    void record(VkCommandBuffer cb, const Scene& scene, VkDeviceAddress frameData, uint32_t frameIndex) const;

    [[nodiscard]] VkBuffer cameraCommands(uint32_t frameIndex) const
    {
        return frames_[frameIndex].cameraCommands.handle();
    }

    [[nodiscard]] VkBuffer shadowCommands(uint32_t frameIndex) const
    {
        return frames_[frameIndex].shadowCommands.handle();
    }

  private:
    struct FrameCommands
    {
        Buffer cameraCommands;
        Buffer shadowCommands;
    };

    [[nodiscard]] std::expected<ComputePipeline, std::string> build() const;

    const Device& device_;
    const ShaderCompiler& shaderCompiler_;
    const PipelineCache& pipelineCache_;
    std::filesystem::path shaderPath_;
    ComputePipeline pipeline_;
    std::array<FrameCommands, FrameResources::maxFramesInFlight> frames_;
};
