#pragma once

#include <volk.h>

#include <glm/glm.hpp>

#include "render/shadow_pass.h"
#include "vk/shader_pipeline.h"

#include <array>
#include <cstdint>
#include <filesystem>

class BindlessTextures;
struct DrawCommands;
class Device;
class Scene;
class PipelineCache;
class ShaderCompiler;
class ViewportTarget;

struct FrameData
{
    glm::mat4 view;
    glm::mat4 projection;
    glm::mat4 inverseProjection;
    glm::vec4 directionToLight;
    glm::vec4 cameraPosition;
    glm::vec4 lightRadiance;
    std::array<glm::mat4, ShadowPass::cascadeCount> lightViewProjections;
    // Per cascade: the view-space depth where it ends, and the world-space size of one of its texels.
    glm::vec4 cascadeSplitDepths;
    glm::vec4 cascadeTexelSizes;
    uint32_t shadowMapTextureIndex;
    float normalOffset;
    uint32_t showCascades;
    uint32_t environmentTextureIndex;
    // Last frame's projection * view, for motion vectors.
    glm::mat4 previousViewProjection;
    // World-space frustum planes for culling, see frustumPlanes() in scene/camera.h.
    std::array<glm::vec4, 6> cameraFrustumPlanes;
    std::array<std::array<glm::vec4, 6>, ShadowPass::cascadeCount> cascadeFrustumPlanes;
    uint32_t ssaoTextureIndex;
    // Set when the depth prepass turns alpha into sample coverage instead of discarding whole pixels.
    uint32_t alphaToCoverage;
    std::array<uint32_t, 2> padding{};
};
static_assert(ShadowPass::cascadeCount == 4, "cascadeSplitDepths and cascadeTexelSizes hold one float per cascade");
static_assert(sizeof(FrameData) == 1104);

struct DrawConstants
{
    VkDeviceAddress frame;
    VkDeviceAddress draws;
    VkDeviceAddress transforms;
    VkDeviceAddress materials;
    uint32_t cascadeIndex;
};

// Draws the scene into the viewport's HDR image, depth-testing against the depth prepass, then leaves the HDR image
// ready to be sampled. With MSAA it draws into the multisampled HDR image and resolves it into that one.
// Throws std::runtime_error from the constructor if the shader fails to compile.
class ScenePass
{
  public:
    ScenePass(const Device& device, const ShaderCompiler& shaderCompiler, const PipelineCache& pipelineCache,
              const BindlessTextures& textures, std::filesystem::path shaderPath,
              std::filesystem::path skyboxShaderPath);

    // Keeps the current pipelines if a shader fails to compile.
    void reloadShaders()
    {
        pipeline_.reload();
        skyboxPipeline_.reload();
    }

    // Must match the viewport's sample count when recording.
    void setSampleCount(VkSampleCountFlagBits sampleCount)
    {
        pipeline_.setSampleCount(sampleCount);
        skyboxPipeline_.setSampleCount(sampleCount);
    }

    void record(VkCommandBuffer cb, const ViewportTarget& target, const Scene& scene, const DrawCommands& drawCommands,
                VkDeviceAddress frameData) const;

  private:
    const BindlessTextures& textures_;
    ShaderPipeline pipeline_;
    ShaderPipeline skyboxPipeline_;
};
