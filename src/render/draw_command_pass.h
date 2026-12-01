#pragma once

#include <volk.h>

#include "render/scene_draws.h"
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
    VkDeviceAddress cameraDrawCount;
    VkDeviceAddress shadowCommands;
    VkDeviceAddress shadowDrawCount;
    uint32_t drawCount;
};

// Builds the scene's indirect draw lists on the GPU: one for the camera passes with the draws outside the frustum
// culled, and one for the shadow passes with every draw. Each list is packed, with its length in a count buffer.
// Each frame in flight has its own lists, so a frame never overwrites commands an earlier frame is still drawing.
// Throws std::runtime_error from the constructor if the shader fails to compile.
class DrawCommandPass
{
  public:
    DrawCommandPass(const Device& device, const Allocator& allocator, const ShaderCompiler& shaderCompiler,
                    const PipelineCache& pipelineCache, std::filesystem::path shaderPath, const Scene& scene);

    // Keeps the current pipeline if the shader fails to compile.
    void reloadShaders();

    // Leaves the frame's lists ready to be read by indirect draws, and its counts by the host.
    void record(VkCommandBuffer cb, const Scene& scene, VkDeviceAddress frameData, uint32_t frameIndex) const;

    [[nodiscard]] DrawCommands cameraCommands(uint32_t frameIndex) const
    {
        return frames_[frameIndex].camera.view();
    }

    [[nodiscard]] DrawCommands shadowCommands(uint32_t frameIndex) const
    {
        return frames_[frameIndex].shadow.view();
    }

    // How many draws survived culling the last time this frame's lists were built.
    // Only valid once that frame's fence has signaled.
    [[nodiscard]] uint32_t visibleCameraDraws(uint32_t frameIndex) const;

  private:
    struct DrawList
    {
        Buffer commands;
        // Host-visible, so the CPU can read it back for the stats panel.
        Buffer count;

        [[nodiscard]] DrawCommands view() const
        {
            return {.commands = commands.handle(), .count = count.handle()};
        }
    };

    struct FrameLists
    {
        DrawList camera;
        DrawList shadow;
    };

    [[nodiscard]] std::expected<ComputePipeline, std::string> build() const;

    const Device& device_;
    const ShaderCompiler& shaderCompiler_;
    const PipelineCache& pipelineCache_;
    std::filesystem::path shaderPath_;
    ComputePipeline pipeline_;
    std::array<FrameLists, FrameResources::maxFramesInFlight> frames_;
};
