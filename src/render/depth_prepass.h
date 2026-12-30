#pragma once

#include <volk.h>

#include "vk/shader_pipeline.h"

#include <filesystem>

class BindlessTextures;
struct DrawCommands;
class Device;
class Scene;
class PipelineCache;
class ShaderCompiler;
class ViewportTarget;

// Draws the opaque scene into the viewport's depth, normal and motion images and leaves them ready to read.
// With MSAA it draws into the multisampled images and resolves them into those.
// Throws std::runtime_error from the constructor if the shader fails to compile.
class DepthPrepass
{
  public:
    DepthPrepass(const Device& device, const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache,
                 const BindlessTextures& textures, std::filesystem::path shaderPath);

    // Keeps the current pipeline if the shader fails to compile.
    void reloadShaders()
    {
        pipeline_.reload();
    }

    // Must match the viewport's sample count when recording.
    void setSampleCount(VkSampleCountFlagBits sampleCount)
    {
        pipeline_.setSampleCount(sampleCount);
    }

    void record(VkCommandBuffer cb, const ViewportTarget& target, const Scene& scene, const DrawCommands& drawCommands,
                VkDeviceAddress frameData) const;

  private:
    const BindlessTextures& textures_;
    ShaderPipeline pipeline_;
};
