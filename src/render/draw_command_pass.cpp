#include "render/draw_command_pass.h"

#include "scene/scene.h"
#include "util/expected.h"
#include "vk/device.h"
#include "vk/pipeline_cache.h"
#include "vk/shader_compiler.h"
#include "vk/sync.h"

#include <cstddef>
#include <print>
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
      shaderPath_{std::move(shaderPath)}, pipeline_{orThrow(build())}
{
    const VkDeviceSize commandsSize = scene.draws().size() * sizeof(VkDrawIndexedIndirectCommand);
    const auto createDrawList = [&]
    {
        DrawList list{
            .commands = Buffer{allocator, commandsSize,
                               VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT},
            .count = Buffer{allocator, sizeof(uint32_t),
                            VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                                VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                            VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT}};
        // The stats panel reads the count before the frame first runs.
        constexpr uint32_t zero{0};
        list.count.write(std::as_bytes(std::span{&zero, 1}));
        return list;
    };
    for (FrameLists& frame : frames_)
        frame = FrameLists{.camera = createDrawList(), .shadow = createDrawList()};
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
    const FrameLists& lists = frames_[frameIndex];

    vkCmdFillBuffer(cb, lists.camera.count.handle(), 0, VK_WHOLE_SIZE, 0);
    vkCmdFillBuffer(cb, lists.shadow.count.handle(), 0, VK_WHOLE_SIZE, 0);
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
                                         .cameraCommands = lists.camera.commands.deviceAddress(),
                                         .cameraDrawCount = lists.camera.count.deviceAddress(),
                                         .shadowCommands = lists.shadow.commands.deviceAddress(),
                                         .shadowDrawCount = lists.shadow.count.deviceAddress(),
                                         .drawCount = drawCount};
    vkCmdPushConstants(cb, pipeline_.layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(constants), &constants);
    vkCmdDispatch(cb, (drawCount + groupSize - 1) / groupSize, 1, 1);

    // The indirect draws read their commands and counts from the buffers the shader just wrote. The host stage
    // makes the camera count visible to the CPU once the frame's fence signals.
    pipelineBarrier(cb, VkMemoryBarrier2{.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
                                         .srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                         .srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                         .dstStageMask = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT |
                                                         VK_PIPELINE_STAGE_2_HOST_BIT,
                                         .dstAccessMask =
                                             VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_HOST_READ_BIT});
}

uint32_t DrawCommandPass::visibleCameraDraws(uint32_t frameIndex) const
{
    uint32_t count{0};
    frames_[frameIndex].camera.count.read(std::as_writable_bytes(std::span{&count, 1}));
    return count;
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
