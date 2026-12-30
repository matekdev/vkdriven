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

// Must match MsaaResolveConstants in msaa_resolve.slang.
struct MsaaResolveConstants
{
    uint32_t hdrTextureIndex;
    uint32_t sampleCount;
    float exposure;
    uint32_t weighted;
};

// Averages the viewport's multisampled HDR image into its single-sample one, leaving that ready to be sampled.
// Only for frames rendered with MSAA.
// Throws std::runtime_error from the constructor if the shader fails to compile.
class MsaaResolvePass
{
  public:
    MsaaResolvePass(const Device& device, const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache,
                    const BindlessTextures& textures, std::filesystem::path shaderPath);

    // Keeps the current pipeline if the shader fails to compile.
    void reloadShaders()
    {
        pipeline_.reload();
    }

    // exposure is the one the tonemap pass will use, so the weights match what ends up on screen.
    void record(VkCommandBuffer cb, const ViewportTarget& target, uint32_t multisampledHdrTextureIndex, float exposure,
                bool weighted) const;

  private:
    const BindlessTextures& textures_;
    ShaderPipeline pipeline_;
};
