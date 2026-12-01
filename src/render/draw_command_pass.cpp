#include "render/draw_command_pass.h"

#include "scene/scene.h"
#include "util/expected.h"
#include "vk/device.h"
#include "vk/pipeline_cache.h"
#include "vk/shader_compiler.h"
#include "vk/sync.h"

#include <print>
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
      shaderPath_{std::move(shaderPath)}, pipeline_{orThrow(build())}
{
    const VkDeviceSize size = scene.draws().size() * sizeof(VkDrawIndexedIndirectCommand);
    constexpr VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    for (FrameCommands& frame : frames_)
    {
        frame.cameraCommands = Buffer{allocator, size, usage};
        frame.shadowCommands = Buffer{allocator, size, usage};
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
    const auto drawCount = static_cast<uint32_t>(scene.draws().size());

    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_.handle());
    const DrawCommandConstants constants{.frame = frameData,
                                         .draws = scene.drawBufferAddress(),
                                         .primitives = scene.primitiveBufferAddress(),
                                         .transforms = scene.transformBufferAddress(),
                                         .cameraCommands = frames_[frameIndex].cameraCommands.deviceAddress(),
                                         .shadowCommands = frames_[frameIndex].shadowCommands.deviceAddress(),
                                         .drawCount = drawCount};
    vkCmdPushConstants(cb, pipeline_.layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(constants), &constants);
    vkCmdDispatch(cb, (drawCount + groupSize - 1) / groupSize, 1, 1);

    // The indirect draws read their parameters from the buffers the shader just wrote.
    pipelineBarrier(cb, VkMemoryBarrier2{.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
                                         .srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                         .srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                         .dstStageMask = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT,
                                         .dstAccessMask = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT});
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
