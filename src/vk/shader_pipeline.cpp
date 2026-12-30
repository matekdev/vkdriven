#include "vk/shader_pipeline.h"

#include "util/expected.h"
#include "vk/device.h"
#include "vk/pipeline_cache.h"
#include "vk/shader_compiler.h"

#include <print>
#include <utility>

ShaderPipeline::ShaderPipeline(const Device& device, const ShaderCompiler& shaderCompiler,
                               const PipelineCache& pipelineCache, std::filesystem::path shaderPath,
                               const GraphicsPipelineInfo& info)
    : device_{device}, shaderCompiler_{shaderCompiler}, pipelineCache_{pipelineCache},
      shaderPath_{std::move(shaderPath)}, info_{info},
      shaderModule_{orThrow(shaderCompiler.compile(device, shaderPath_))}, pipeline_{build()}
{
}

void ShaderPipeline::reload()
{
    auto reloadedModule = shaderCompiler_.compile(device_, shaderPath_);
    if (!reloadedModule)
    {
        std::println(stderr, "{}", reloadedModule.error());
        return;
    }
    device_.waitIdle();
    shaderModule_ = std::move(*reloadedModule);
    pipeline_ = build();
    std::println("Reloaded {}", shaderPath_.string());
}

void ShaderPipeline::setSampleCount(VkSampleCountFlagBits sampleCount)
{
    if (info_.sampleCount == sampleCount)
        return;
    info_.sampleCount = sampleCount;
    device_.waitIdle();
    pipeline_ = build();
}

GraphicsPipeline ShaderPipeline::build() const
{
    return GraphicsPipeline{device_, pipelineCache_.handle(), shaderModule_.get(), info_};
}
