#pragma once

#include <volk.h>

#include "vk/graphics_pipeline.h"
#include "vk/handle.h"

#include <filesystem>

class Device;
class PipelineCache;
class ShaderCompiler;

// A graphics pipeline built from a Slang file, rebuilt from the same file and settings on reload().
// Throws std::runtime_error from the constructor if the shader fails to compile.
class ShaderPipeline
{
  public:
    ShaderPipeline(const Device& device, const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache,
                   std::filesystem::path shaderPath, const GraphicsPipelineInfo& info);

    // Keeps the current pipeline if the shader fails to compile.
    void reload();

    // Rebuilds the pipeline from the shader that's already compiled, if the count changed.
    void setSampleCount(VkSampleCountFlagBits sampleCount);

    [[nodiscard]] VkPipeline handle() const
    {
        return pipeline_.handle();
    }

    [[nodiscard]] VkPipelineLayout layout() const
    {
        return pipeline_.layout();
    }

  private:
    [[nodiscard]] GraphicsPipeline build() const;

    const Device& device_;
    const ShaderCompiler& shaderCompiler_;
    const PipelineCache& pipelineCache_;
    std::filesystem::path shaderPath_;
    GraphicsPipelineInfo info_;
    DeviceHandle<VkShaderModule> shaderModule_;
    GraphicsPipeline pipeline_;
};
