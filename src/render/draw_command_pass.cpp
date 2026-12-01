#include "render/draw_command_pass.h"

#include "scene/scene.h"
#include "util/expected.h"
#include "vk/device.h"
#include "vk/pipeline_cache.h"
#include "vk/shader_compiler.h"
#include "vk/sync.h"

#include <cstddef>
#include <print>
#include <ranges>
#include <span>
#include <utility>

namespace
{

// Must match groupSize in shaders/draw_commands.slang.
constexpr uint32_t groupSize = 64;

} // namespace

DrawCommandPass::DrawCommandPass(const Device& device, const Allocator& allocator,
                                 const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache,
                                 std::filesystem::path shaderPath, const Scene& scene)
    : device_{device}, shaderCompiler_{shaderCompiler}, pipelineCache_{pipelineCache},
      shaderPath_{std::move(shaderPath)}, pipeline_{orThrow(build())},
      drawCount_{static_cast<uint32_t>(scene.draws().size())}
{
    static_assert(sizeof(VisibleDrawCounts) == listCount * sizeof(uint32_t));
    // The stats panel reads the counts before each frame first runs.
    constexpr VisibleDrawCounts noDraws{};
    for (FrameLists& frame : frames_)
    {
        frame.commands = Buffer{allocator, VkDeviceSize{listCount} * drawCount_ * sizeof(VkDrawIndexedIndirectCommand),
                                VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT};
        frame.counts = Buffer{allocator, sizeof(VisibleDrawCounts),
                              VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                                  VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                              VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
        frame.counts.write(std::as_bytes(std::span{&noDraws, 1}));
    }
}

void DrawCommandPass::reloadShaders()
{
    auto reloadedPipeline = build();
    if (!reloadedPipeline)
    {
        std::println(stderr, "{}", reloadedPipeline.error());
        return;
    }
    device_.waitIdle();
    pipeline_ = std::move(*reloadedPipeline);
    std::println("Reloaded {}", shaderPath_.string());
}

void DrawCommandPass::record(VkCommandBuffer cb, const Scene& scene, VkDeviceAddress frameData,
                             uint32_t frameIndex) const
{
    const FrameLists& lists = frames_[frameIndex];

    vkCmdFillBuffer(cb, lists.counts.handle(), 0, VK_WHOLE_SIZE, 0);
    // The shader's atomic adds read and write the counts, so they have to start from the zeros.
    pipelineBarrier(cb, VkMemoryBarrier2{.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
                                         .srcStageMask = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT,
                                         .srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                         .dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                         .dstAccessMask =
                                             VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT});

    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_.handle());
    const DrawCommandConstants constants{.frame = frameData,
                                         .draws = scene.drawBufferAddress(),
                                         .primitives = scene.primitiveBufferAddress(),
                                         .transforms = scene.transformBufferAddress(),
                                         .commands = lists.commands.deviceAddress(),
                                         .counts = lists.counts.deviceAddress(),
                                         .drawCount = drawCount_};
    vkCmdPushConstants(cb, pipeline_.layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(constants), &constants);
    vkCmdDispatch(cb, (drawCount_ + groupSize - 1) / groupSize, 1, 1);

    // The indirect draws read their commands and counts from the buffers the shader just wrote. The host stage
    // makes the counts visible to the CPU once the frame's fence signals.
    pipelineBarrier(cb, VkMemoryBarrier2{.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
                                         .srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                         .srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                         .dstStageMask = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT |
                                                         VK_PIPELINE_STAGE_2_HOST_BIT,
                                         .dstAccessMask =
                                             VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_HOST_READ_BIT});
}

std::array<DrawCommands, ShadowPass::cascadeCount> DrawCommandPass::cascadeCommands(uint32_t frameIndex) const
{
    std::array<DrawCommands, ShadowPass::cascadeCount> commands{};
    for (const auto [cascade, cascadeCommands] : std::views::enumerate(commands))
        cascadeCommands = list(frameIndex, firstCascadeList + static_cast<uint32_t>(cascade));
    return commands;
}

VisibleDrawCounts DrawCommandPass::visibleDrawCounts(uint32_t frameIndex) const
{
    VisibleDrawCounts counts{};
    frames_[frameIndex].counts.read(std::as_writable_bytes(std::span{&counts, 1}));
    return counts;
}

DrawCommands DrawCommandPass::list(uint32_t frameIndex, uint32_t listIndex) const
{
    const FrameLists& lists = frames_[frameIndex];
    return {.commands = lists.commands.handle(),
            .commandsOffset = VkDeviceSize{listIndex} * drawCount_ * sizeof(VkDrawIndexedIndirectCommand),
            .count = lists.counts.handle(),
            .countOffset = VkDeviceSize{listIndex} * sizeof(uint32_t)};
}

std::expected<ComputePipeline, std::string> DrawCommandPass::build() const
{
    return shaderCompiler_.compile(device_, shaderPath_)
        .transform(
            [&](const DeviceHandle<VkShaderModule>& shaderModule)
            {
                return ComputePipeline{device_, pipelineCache_.handle(), shaderModule.get(),
                                       {.pushConstantSize = sizeof(DrawCommandConstants)}};
            });
}
