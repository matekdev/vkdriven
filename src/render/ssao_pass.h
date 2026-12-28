#pragma once

#include <volk.h>

#include "vk/buffer.h"
#include "vk/handle.h"
#include "vk/image.h"
#include "vk/shader_pipeline.h"

#include <cstdint>
#include <filesystem>

class Allocator;
class BindlessTextures;
class CommandPool;
class Device;
class PipelineCache;
class ShaderCompiler;
class ViewportTarget;

struct SsaoSettings
{
    bool enabled{true};
    float radius{0.55f};
    float bias{0.025f};
    uint32_t sampleCount{32};
    float power{1.5f};
    bool rangeCheck{true};
    bool useNoise{true};
    bool blur{true};
};

struct SsaoTextureIndices
{
    uint32_t depth;
    uint32_t normal;
    uint32_t noise;
    uint32_t ssao;
};

struct SsaoConstants
{
    VkDeviceAddress frame;
    VkDeviceAddress kernel;
    uint32_t depthTextureIndex;
    uint32_t normalTextureIndex;
    uint32_t noiseTextureIndex;
    float radius;
    float bias;
    uint32_t sampleCount;
    float power;
    uint32_t rangeCheck;
    uint32_t useNoise;
};

struct SsaoBlurConstants
{
    VkDeviceAddress frame;
    uint32_t ssaoTextureIndex;
    uint32_t depthTextureIndex;
    uint32_t blur;
};

class SsaoPass
{
  public:
    static constexpr uint32_t maxSampleCount = 64;
    static constexpr uint32_t noiseSize = 4;

    SsaoPass(const Device& device, const Allocator& allocator, const CommandPool& commandPool,
             const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache, const BindlessTextures& textures,
             std::filesystem::path shaderPath, std::filesystem::path blurShaderPath);

    [[nodiscard]] VkDescriptorImageInfo noiseDescriptorInfo() const
    {
        return {.sampler = noiseSampler_.get(),
                .imageView = noiseImage_.view(),
                .imageLayout = VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL};
    }

    void reloadShaders()
    {
        pipeline_.reload();
        blurPipeline_.reload();
    }

    void record(VkCommandBuffer cb, const ViewportTarget& target, const SsaoTextureIndices& textureIndices,
                VkDeviceAddress frameData, const SsaoSettings& settings) const;

  private:
    const BindlessTextures& textures_;
    Buffer kernelBuffer_;
    Image noiseImage_;
    DeviceHandle<VkSampler> noiseSampler_;
    ShaderPipeline pipeline_;
    ShaderPipeline blurPipeline_;
};
