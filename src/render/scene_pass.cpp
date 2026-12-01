#include "render/scene_pass.h"

#include "render/scene_draws.h"
#include "ui/viewport_target.h"
#include "vk/bindless_textures.h"
#include "vk/commands.h"
#include "vk/device.h"
#include "vk/sync.h"

#include <array>
#include <utility>

ScenePass::ScenePass(const Device& device, const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache,
                     const BindlessTextures& textures, std::filesystem::path shaderPath,
                     std::filesystem::path skyboxShaderPath)
    : textures_{textures}, pipeline_{device,
                                     shaderCompiler,
                                     pipelineCache,
                                     std::move(shaderPath),
                                     {.setLayout = textures.layout(),
                                      .pushConstantSize = sizeof(DrawConstants),
                                      .colorFormats = {ViewportTarget::hdrFormat},
                                      .depthFormat = device.depthFormat(),
                                      .depthWrite = false,
                                      .depthCompareOp = VK_COMPARE_OP_EQUAL}},
      skyboxPipeline_{device,
                      shaderCompiler,
                      pipelineCache,
                      std::move(skyboxShaderPath),
                      {.setLayout = textures.layout(),
                       .pushConstantSize = sizeof(DrawConstants),
                       .colorFormats = {ViewportTarget::hdrFormat},
                       .depthFormat = device.depthFormat(),
                       .depthWrite = false,
                       .vertexInput = VertexInput::None}}
{
}

void ScenePass::record(VkCommandBuffer cb, const ViewportTarget& target, const Scene& scene,
                       const DrawCommands& drawCommands, VkDeviceAddress frameData) const
{
    const VkExtent2D extent = target.extent();

    // The previous frame's UI pass may still be sampling the viewport image, so wait for its fragment
    // shaders before overwriting it. The image is cleared anyway, so the old contents are discarded.
    pipelineBarrier(
        cb,
        std::to_array<VkImageMemoryBarrier2>({
            {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
             .srcStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
             .srcAccessMask = VK_ACCESS_2_NONE,
             .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
             .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
             .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
             .newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
             .image = target.hdr().handle(),
             .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_COLOR_BIT)},
            // The depth prepass wrote depth; this pass only tests against it, so the layout stays the same.
            {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
             .srcStageMask = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
             .srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
             .dstStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
             .dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
             .oldLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
             .newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
             .image = target.depth().handle(),
             .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_DEPTH_BIT)},
        }));

    VkRenderingAttachmentInfo hdrAttachmentInfo{.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                                                .imageView = target.hdr().view(),
                                                .imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                                                .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                                                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                                                .clearValue{.color{0.0f, 0.0f, 0.0f, 1.0f}}};
    VkRenderingAttachmentInfo depthAttachmentInfo{.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                                                  .imageView = target.depth().view(),
                                                  .imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                                                  .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
                                                  .storeOp = VK_ATTACHMENT_STORE_OP_STORE};
    VkRenderingInfo renderingInfo{.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
                                  .renderArea{.extent = extent},
                                  .layerCount = 1,
                                  .colorAttachmentCount = 1,
                                  .pColorAttachments = &hdrAttachmentInfo,
                                  .pDepthAttachment = &depthAttachmentInfo};
    vkCmdBeginRendering(cb, &renderingInfo);

    setViewportAndScissor(cb, extent);

    recordSceneDraws(cb, pipeline_, textures_, scene, drawCommands, frameData);

    // After the scene, so the depth test skips every pixel the geometry already covers.
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, skyboxPipeline_.handle());
    const VkDescriptorSet textureSet = textures_.set();
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, skyboxPipeline_.layout(), 0, 1, &textureSet, 0,
                            nullptr);
    const DrawConstants constants{.frame = frameData};
    vkCmdPushConstants(cb, skyboxPipeline_.layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof(DrawConstants), &constants);
    vkCmdDraw(cb, 3, 1, 0, 0);

    vkCmdEndRendering(cb);

    pipelineBarrier(cb, {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                         .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                         .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                         .dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                         .dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                         .oldLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                         .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                         .image = target.hdr().handle(),
                         .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_COLOR_BIT)});
}
