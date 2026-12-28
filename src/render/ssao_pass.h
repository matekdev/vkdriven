#pragma once

#include <volk.h>

#include "vk/buffer.h"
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
};

struct SsaoTextureIndices
{
    uint32_t depth;
    uint32_t normal;
};

struct SsaoConstants
{
    VkDeviceAddress frame;
    VkDeviceAddress kernel;
    SsaoTextureIndices textures;
    float radius;
    float bias;
    uint32_t sampleCount;
    float power;
    uint32_t rangeCheck;
};

class SsaoPass
{
  public:
    static constexpr uint32_t maxSampleCount = 64;

    SsaoPass(const Device& device, const Allocator& allocator, const CommandPool& commandPool,
             const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache,
             const BindlessTextures& textures, std::filesystem::path shaderPath);

    void reloadShaders()
    {
        pipeline_.reload();
    }

    void record(VkCommandBuffer cb, const ViewportTarget& target, const SsaoTextureIndices& textureIndices,
                VkDeviceAddress frameData, const SsaoSettings& settings) const;

  private:
    const BindlessTextures& textures_;
    Buffer kernelBuffer_;
    ShaderPipeline pipeline_;
};
