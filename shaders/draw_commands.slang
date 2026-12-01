// Must match Draw in common.slang and src/scene/scene.h. Not imported from common, because common declares the
// graphics passes' push constants.
struct Draw
{
    uint primitiveIndex;
    uint materialIndex;
    uint transformIndex;
};

// Must match Primitive in src/scene/scene.h.
struct Primitive
{
    uint firstIndex;
    uint indexCount;
    int vertexOffset;
    uint materialIndex;
};

// VkDrawIndexedIndirectCommand.
struct DrawIndexedIndirectCommand
{
    uint indexCount;
    uint instanceCount;
    uint firstIndex;
    int vertexOffset;
    uint firstInstance;
};

struct DrawCommandConstants
{
    Draw* draws;
    Primitive* primitives;
    DrawIndexedIndirectCommand* commands;
    uint drawCount;
};

[[vk::push_constant]] DrawCommandConstants constants;

static const uint groupSize = 64;

[shader("compute")]
[numthreads(groupSize, 1, 1)]
void main(uint3 threadId: SV_DispatchThreadID)
{
    uint drawIndex = threadId.x;
    // The last group runs past the end unless drawCount is a multiple of the group size.
    if (drawIndex >= constants.drawCount)
        return;

    Primitive primitive = constants.primitives[constants.draws[drawIndex].primitiveIndex];

    DrawIndexedIndirectCommand command;
    command.indexCount = primitive.indexCount;
    command.instanceCount = 1;
    command.firstIndex = primitive.firstIndex;
    command.vertexOffset = primitive.vertexOffset;
    // The graphics shaders read it back as SV_StartInstanceLocation to find their Draw.
    command.firstInstance = drawIndex;
    constants.commands[drawIndex] = command;
}
