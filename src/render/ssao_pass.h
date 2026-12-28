#pragma once

#include <volk.h>

#include "vk/shader_pipeline.h"

#include <cstdint>
#include <filesystem>

class BindlessTextures;
class Device;
class PipelineCache;
class ShaderCompiler;
class ViewportTarget;

struct SsaoTextureIndices
{
    uint32_t depth;
    uint32_t normal;
};

struct SsaoConstants
{
    VkDeviceAddress frame;
    SsaoTextureIndices textures;
};

class SsaoPass
{
  public:
    SsaoPass(const Device& device, const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache,
             const BindlessTextures& textures, std::filesystem::path shaderPath);

    void reloadShaders()
    {
        pipeline_.reload();
    }

    void record(VkCommandBuffer cb, const ViewportTarget& target, const SsaoTextureIndices& textureIndices,
                VkDeviceAddress frameData) const;

  private:
    const BindlessTextures& textures_;
    ShaderPipeline pipeline_;
};
