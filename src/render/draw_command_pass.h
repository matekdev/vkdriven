#pragma once

#include <volk.h>

#include "render/scene_draws.h"
#include "render/shadow_pass.h"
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
    // Keeps culling against the frusta from when it was frozen, so you can fly out and see what's culled.
    bool freeze{false};
};

// Must match DrawCommandConstants in shaders/draw_commands.slang.
struct DrawCommandConstants
{
    VkDeviceAddress frame;
    VkDeviceAddress draws;
    VkDeviceAddress primitives;
    VkDeviceAddress transforms;
    VkDeviceAddress commands;
    VkDeviceAddress counts;
    uint32_t drawCount;
};

// How many draws each list got. Laid out like the counts buffer, so it's read back in one go.
struct VisibleDrawCounts
{
    uint32_t camera{0};
    std::array<uint32_t, ShadowPass::cascadeCount> cascades{};
};

// Builds the scene's indirect draw lists on the GPU: one for the camera passes and one per shadow cascade, each
// with the draws outside its frustum culled. Each list is packed, with its length in a count buffer.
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
        return list(frameIndex, cameraList);
    }

    [[nodiscard]] std::array<DrawCommands, ShadowPass::cascadeCount> cascadeCommands(uint32_t frameIndex) const;

    // The counts from the last time this frame's lists were built. Only valid once that frame's fence has signaled.
    [[nodiscard]] VisibleDrawCounts visibleDrawCounts(uint32_t frameIndex) const;

  private:
    // Must match the list order in shaders/draw_commands.slang.
    static constexpr uint32_t cameraList = 0;
    static constexpr uint32_t firstCascadeList = 1;
    static constexpr uint32_t listCount = firstCascadeList + ShadowPass::cascadeCount;

    struct FrameLists
    {
        // listCount lists of drawCount_ slots each, back to back.
        Buffer commands;
        // One uint32 per list. Host-visible, so the CPU can read them back for the stats panel.
        Buffer counts;
    };

    [[nodiscard]] DrawCommands list(uint32_t frameIndex, uint32_t listIndex) const;
    [[nodiscard]] std::expected<ComputePipeline, std::string> build() const;

    const Device& device_;
    const ShaderCompiler& shaderCompiler_;
    const PipelineCache& pipelineCache_;
    std::filesystem::path shaderPath_;
    ComputePipeline pipeline_;
    uint32_t drawCount_;
    std::array<FrameLists, FrameResources::maxFramesInFlight> frames_;
};
