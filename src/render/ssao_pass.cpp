#include "render/ssao_pass.h"

#include <glm/glm.hpp>

#include "ui/viewport_target.h"
#include "vk/allocator.h"
#include "vk/bindless_textures.h"
#include "vk/check.h"
#include "vk/command_pool.h"
#include "vk/commands.h"
#include "vk/device.h"
#include "vk/sync.h"
#include "vk/upload.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <random>
#include <span>
#include <utility>

namespace
{

float radicalInverseBase2(uint32_t n)
{
    uint32_t reversed = 0;
    for (int bit = 0; bit < 32; bit++)
    {
        reversed = (reversed << 1) | (n & 1u);
        n >>= 1;
    }
    return static_cast<float>(reversed) * 0x1p-32f;
}

std::array<glm::vec4, SsaoPass::maxSampleCount> generateHemisphereKernel()
{
    std::mt19937 rng{42};
    std::uniform_real_distribution<float> unitSigned{-1.0f, 1.0f};
    std::uniform_real_distribution<float> unitHemisphereZ{0.05f, 1.0f};

    std::array<glm::vec4, SsaoPass::maxSampleCount> kernel{};
    for (uint32_t i = 0; i < SsaoPass::maxSampleCount; i++)
    {
        glm::vec3 sample{unitSigned(rng), unitSigned(rng), unitHemisphereZ(rng)};
        sample = glm::normalize(sample);

        const float t = radicalInverseBase2(i + 1);
        const float scale = std::lerp(0.1f, 1.0f, t * t);
        sample *= scale;

        kernel[i] = glm::vec4{sample, 0.0f};
    }
    return kernel;
}

Image createNoiseImage(const Allocator& allocator, const CommandPool& commandPool)
{
    constexpr uint32_t texelCount = SsaoPass::noiseSize * SsaoPass::noiseSize;
    std::mt19937 rng{1337};
    std::uniform_real_distribution<float> jitter{0.0f, 1.0f};

    std::array<glm::vec2, texelCount> rotations{};
    for (uint32_t i = 0; i < texelCount; i++)
    {
        const float angle = (static_cast<float>(i) + jitter(rng)) / static_cast<float>(texelCount) *
                            (2.0f * std::numbers::pi_v<float>);
        rotations[i] = {std::cos(angle), std::sin(angle)};
    }
    std::ranges::shuffle(rotations, rng);

    const std::span<const std::byte> pixelBytes = std::as_bytes(std::span{rotations});
    Buffer stagingBuffer{allocator, pixelBytes.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                         VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
    stagingBuffer.write(pixelBytes);

    VkImageCreateInfo imageCI{.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
                              .imageType = VK_IMAGE_TYPE_2D,
                              .format = VK_FORMAT_R32G32_SFLOAT,
                              .extent{.width = SsaoPass::noiseSize, .height = SsaoPass::noiseSize, .depth = 1},
                              .mipLevels = 1,
                              .arrayLayers = 1,
                              .samples = VK_SAMPLE_COUNT_1_BIT,
                              .tiling = VK_IMAGE_TILING_OPTIMAL,
                              .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                              .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
    Image image{allocator, imageCI, VK_IMAGE_ASPECT_COLOR_BIT};

    commandPool.submitImmediate(
        [&](VkCommandBuffer cb)
        {
            pipelineBarrier(cb, {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                                 .srcStageMask = VK_PIPELINE_STAGE_2_NONE,
                                 .srcAccessMask = VK_ACCESS_2_NONE,
                                 .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                                 .dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                 .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                                 .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                 .image = image.handle(),
                                 .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_COLOR_BIT)});

            const VkBufferImageCopy copyRegion{
                .imageSubresource{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .mipLevel = 0, .layerCount = 1},
                .imageExtent{.width = SsaoPass::noiseSize, .height = SsaoPass::noiseSize, .depth = 1}};
            vkCmdCopyBufferToImage(cb, stagingBuffer.handle(), image.handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                                   &copyRegion);

            pipelineBarrier(cb, {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                                 .srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                                 .srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                 .dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                                 .dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                                 .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                 .newLayout = VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL,
                                 .image = image.handle(),
                                 .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_COLOR_BIT)});
        });

    return image;
}

DeviceHandle<VkSampler> createNoiseSampler(const Device& device)
{
    VkSamplerCreateInfo samplerCI{.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
                                  .magFilter = VK_FILTER_NEAREST,
                                  .minFilter = VK_FILTER_NEAREST,
                                  .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
                                  .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
                                  .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
                                  .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT};
    VkSampler sampler{VK_NULL_HANDLE};
    chk(vkCreateSampler(device.handle(), &samplerCI, nullptr, &sampler));
    return {device.handle(), sampler};
}

void transitionToColorAttachment(VkCommandBuffer cb, const Image& image)
{
    pipelineBarrier(cb, {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                         .srcStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                         .srcAccessMask = VK_ACCESS_2_NONE,
                         .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                         .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                         .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
                         .newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                         .image = image.handle(),
                         .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_COLOR_BIT)});
}

void transitionToShaderRead(VkCommandBuffer cb, const Image& image)
{
    pipelineBarrier(cb, {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                         .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                         .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                         .dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                         .dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                         .oldLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
                         .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                         .image = image.handle(),
                         .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_COLOR_BIT)});
}

} // namespace

SsaoPass::SsaoPass(const Device& device, const Allocator& allocator, const CommandPool& commandPool,
                   const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache,
                   const BindlessTextures& textures, std::filesystem::path shaderPath,
                   std::filesystem::path blurShaderPath)
    : textures_{textures},
      kernelBuffer_{uploadDeviceLocalBuffer(allocator, commandPool, generateHemisphereKernel(),
                                            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)},
      noiseImage_{createNoiseImage(allocator, commandPool)}, noiseSampler_{createNoiseSampler(device)},
      pipeline_{device,
                shaderCompiler,
                pipelineCache,
                std::move(shaderPath),
                {.setLayout = textures.layout(),
                 .pushConstantSize = sizeof(SsaoConstants),
                 .colorFormats = {ViewportTarget::ssaoFormat},
                 .vertexInput = VertexInput::None}},
      blurPipeline_{device,
                    shaderCompiler,
                    pipelineCache,
                    std::move(blurShaderPath),
                    {.setLayout = textures.layout(),
                     .pushConstantSize = sizeof(SsaoBlurConstants),
                     .colorFormats = {ViewportTarget::ssaoFormat},
                     .vertexInput = VertexInput::None}}
{
}

void SsaoPass::record(VkCommandBuffer cb, const ViewportTarget& target, const SsaoTextureIndices& textureIndices,
                      VkDeviceAddress frameData, const SsaoSettings& settings) const
{
    const VkExtent2D extent = target.extent();
    const VkDescriptorSet textureSet = textures_.set();
    constexpr VkShaderStageFlags pushStages = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    transitionToColorAttachment(cb, target.ssao());
    {
        VkRenderingAttachmentInfo colorAttachmentInfo{
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = target.ssao().view(),
            .imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
            .loadOp = settings.enabled ? VK_ATTACHMENT_LOAD_OP_DONT_CARE : VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue{.color{1.0f, 1.0f, 1.0f, 1.0f}}};
        VkRenderingInfo renderingInfo{.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
                                      .renderArea{.extent = extent},
                                      .layerCount = 1,
                                      .colorAttachmentCount = 1,
                                      .pColorAttachments = &colorAttachmentInfo};
        vkCmdBeginRendering(cb, &renderingInfo);

        if (settings.enabled)
        {
            setViewportAndScissor(cb, extent);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_.handle());
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_.layout(), 0, 1, &textureSet, 0,
                                    nullptr);

            const SsaoConstants constants{.frame = frameData,
                                          .kernel = kernelBuffer_.deviceAddress(),
                                          .depthTextureIndex = textureIndices.depth,
                                          .normalTextureIndex = textureIndices.normal,
                                          .noiseTextureIndex = textureIndices.noise,
                                          .radius = settings.radius,
                                          .bias = settings.bias,
                                          .sampleCount = std::clamp(settings.sampleCount, 1u, maxSampleCount),
                                          .power = settings.power,
                                          .rangeCheck = settings.rangeCheck ? 1u : 0u,
                                          .useNoise = settings.useNoise ? 1u : 0u};
            vkCmdPushConstants(cb, pipeline_.layout(), pushStages, 0, sizeof(SsaoConstants), &constants);
            vkCmdDraw(cb, 3, 1, 0, 0);
        }

        vkCmdEndRendering(cb);
    }
    transitionToShaderRead(cb, target.ssao());

    transitionToColorAttachment(cb, target.ssaoBlur());
    {
        VkRenderingAttachmentInfo colorAttachmentInfo{
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = target.ssaoBlur().view(),
            .imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
            .loadOp = settings.enabled ? VK_ATTACHMENT_LOAD_OP_DONT_CARE : VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue{.color{1.0f, 1.0f, 1.0f, 1.0f}}};
        VkRenderingInfo renderingInfo{.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
                                      .renderArea{.extent = extent},
                                      .layerCount = 1,
                                      .colorAttachmentCount = 1,
                                      .pColorAttachments = &colorAttachmentInfo};
        vkCmdBeginRendering(cb, &renderingInfo);

        if (settings.enabled)
        {
            setViewportAndScissor(cb, extent);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, blurPipeline_.handle());
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, blurPipeline_.layout(), 0, 1, &textureSet, 0,
                                    nullptr);

            const SsaoBlurConstants constants{.ssaoTextureIndex = textureIndices.ssao,
                                              .blur = settings.blur ? 1u : 0u};
            vkCmdPushConstants(cb, blurPipeline_.layout(), pushStages, 0, sizeof(SsaoBlurConstants), &constants);
            vkCmdDraw(cb, 3, 1, 0, 0);
        }

        vkCmdEndRendering(cb);
    }
    transitionToShaderRead(cb, target.ssaoBlur());
}
