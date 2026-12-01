#include "render/shadow_pass.h"

#include "render/scene_draws.h"
#include "render/scene_pass.h"
#include "vk/bindless_textures.h"
#include "vk/check.h"
#include "vk/commands.h"
#include "vk/device.h"
#include "vk/sync.h"

#include <utility>

namespace
{

Image createShadowMap(const Allocator& allocator)
{
    VkImageCreateInfo imageCI{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = ShadowPass::format,
        .extent{.width = ShadowPass::size, .height = ShadowPass::size, .depth = 1},
        .mipLevels = 1,
        .arrayLayers = ShadowPass::cascadeCount,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    return Image{allocator, imageCI, VK_IMAGE_ASPECT_DEPTH_BIT, VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT};
}

// The shadow map's own view covers every layer for sampling; each cascade renders through a view of its one layer.
std::array<DeviceHandle<VkImageView>, ShadowPass::cascadeCount> createCascadeViews(const Device& device,
                                                                                 const Image& shadowMap)
{
    std::array<DeviceHandle<VkImageView>, ShadowPass::cascadeCount> views;
    for (uint32_t cascade = 0; cascade < ShadowPass::cascadeCount; cascade++)
    {
        VkImageViewCreateInfo viewCI{.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                                     .image = shadowMap.handle(),
                                     .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                     .format = ShadowPass::format,
                                     .subresourceRange{.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
                                                       .levelCount = 1,
                                                       .baseArrayLayer = cascade,
                                                       .layerCount = 1}};
        VkImageView view{VK_NULL_HANDLE};
        chk(vkCreateImageView(device.handle(), &viewCI, nullptr, &view));
        views[cascade] = DeviceHandle<VkImageView>{device.handle(), view};
    }
    return views;
}

// A comparison sampler: each lookup returns how much of the 2x2 texels around the point pass
// fragmentDepth >= storedDepth (reverse-Z: lit if nothing is closer to the light), blended by the linear filter.
// Outside the map the border depth is 0, the far plane in reverse-Z, so anything the light's box doesn't cover is lit.
DeviceHandle<VkSampler> createShadowSampler(const Device& device)
{
    VkSamplerCreateInfo samplerCI{.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
                                  .magFilter = VK_FILTER_LINEAR,
                                  .minFilter = VK_FILTER_LINEAR,
                                  .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
                                  .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
                                  .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
                                  .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
                                  .compareEnable = VK_TRUE,
                                  .compareOp = VK_COMPARE_OP_GREATER_OR_EQUAL,
                                  .borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK};
    VkSampler sampler{VK_NULL_HANDLE};
    chk(vkCreateSampler(device.handle(), &samplerCI, nullptr, &sampler));
    return {device.handle(), sampler};
}

} // namespace

ShadowPass::ShadowPass(const Device& device, const Allocator& allocator, const ShaderCompiler& shaderCompiler,
                       const PipelineCache& pipelineCache, const BindlessTextures& textures,
                       std::filesystem::path shaderPath)
    : textures_{textures}, shadowMap_{createShadowMap(allocator)},
      cascadeViews_{createCascadeViews(device, shadowMap_)}, sampler_{createShadowSampler(device)},
      pipeline_{device,
                shaderCompiler,
                pipelineCache,
                std::move(shaderPath),
                {.setLayout = textures.layout(),
                 .pushConstantSize = sizeof(DrawConstants),
                 .depthFormat = format,
                 .dynamicDepthBias = true}}
{
}

void ShadowPass::record(VkCommandBuffer cb, const Scene& scene,
                        const std::array<DrawCommands, cascadeCount>& cascadeCommands, VkDeviceAddress frameData,
                        const ShadowSettings& settings) const
{
    constexpr VkExtent2D extent{.width = size, .height = size};

    // The previous frame's scene pass may still be sampling the shadow map, so wait for its fragment
    // shaders before overwriting it. The depth is cleared anyway, so the old contents are discarded.
    pipelineBarrier(cb, {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                         .srcStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                         .srcAccessMask = VK_ACCESS_2_NONE,
                         .dstStageMask =
                             VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                         .dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                                          VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                         .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                         .newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                         .image = shadowMap_.handle(),
                         .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_DEPTH_BIT, cascadeCount)});

    // Each cascade is its own depth-only pass into its layer. The shader picks the cascade's light matrix
    // from FrameData by the cascade index pushed with the draw constants.
    for (uint32_t cascade = 0; cascade < cascadeCount; cascade++)
    {
        VkRenderingAttachmentInfo depthAttachmentInfo{.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                                                      .imageView = cascadeViews_[cascade].get(),
                                                      .imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                                                      .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                                                      .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                                                      .clearValue{.depthStencil{.depth = 0.0f, .stencil = 0}}};
        VkRenderingInfo renderingInfo{.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
                                      .renderArea{.extent = extent},
                                      .layerCount = 1,
                                      .pDepthAttachment = &depthAttachmentInfo};
        vkCmdBeginRendering(cb, &renderingInfo);

        setViewportAndScissor(cb, extent);
        // Reverse-Z: away from the light is smaller depth, so the bias is negative.
        vkCmdSetDepthBias(cb, -settings.constantBias, 0.0f, -settings.slopeBias);

        recordSceneDraws(cb, pipeline_, textures_, scene, cascadeCommands[cascade], frameData, cascade);
        vkCmdEndRendering(cb);
    }

    // The scene pass reads every cascade in its fragment shader.
    pipelineBarrier(cb, {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                         .srcStageMask = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                         .srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                         .dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                         .dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                         .oldLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                         .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                         .image = shadowMap_.handle(),
                         .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_DEPTH_BIT, cascadeCount)});
}
