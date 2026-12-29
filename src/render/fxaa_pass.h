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

struct FxaaSettings
{
    bool enabled{true};
    // How much details smaller than a pixel get blended. Higher is smoother but blurs textures more.
    float subpixelStrength{0.75f};
};

// Must match FxaaConstants in fxaa.slang.
struct FxaaConstants
{
    uint32_t colorTextureIndex;
    float subpixelStrength;
};

// Antialiases the viewport's tonemapped image into its color image, leaving it ready to be sampled.
// Throws std::runtime_error from the constructor if the shader fails to compile.
class FxaaPass
{
  public:
    FxaaPass(const Device& device, const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache,
             const BindlessTextures& textures, std::filesystem::path shaderPath);

    // Keeps the current pipeline if the shader fails to compile.
    void reloadShaders()
    {
        pipeline_.reload();
    }

    void record(VkCommandBuffer cb, const ViewportTarget& target, uint32_t tonemappedTextureIndex,
                const FxaaSettings& settings) const;

  private:
    const BindlessTextures& textures_;
    ShaderPipeline pipeline_;
};
