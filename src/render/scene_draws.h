#pragma once

#include <volk.h>

class BindlessTextures;
class Scene;
class ShaderPipeline;

#include <cstdint>

// A list of indirect draw commands, packed from the start, and a buffer whose first uint32 says how many to draw.
struct DrawCommands
{
    VkBuffer commands{VK_NULL_HANDLE};
    VkBuffer count{VK_NULL_HANDLE};
};

// Binds the pipeline, the bindless textures and the scene's geometry, then draws the commands in drawCommands.
// Must be called inside vkCmdBeginRendering, after the viewport and scissor are set.
// cascadeIndex selects the light matrix when drawing into a shadow cascade.
void recordSceneDraws(VkCommandBuffer cb, const ShaderPipeline& pipeline, const BindlessTextures& textures,
                      const Scene& scene, const DrawCommands& drawCommands, VkDeviceAddress frameData,
                      uint32_t cascadeIndex = 0);
