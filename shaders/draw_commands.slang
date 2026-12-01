import scene_data;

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
    FrameData* frame;
    Draw* draws;
    Primitive* primitives;
    Transform* transforms;
    DrawIndexedIndirectCommand* cameraCommands;
    DrawIndexedIndirectCommand* shadowCommands;
    uint drawCount;
};

[[vk::push_constant]] DrawCommandConstants constants;

static const uint groupSize = 64;

// Moves the local-space box into world space as a center and half-size. The world box is axis-aligned again,
// so it's a little bigger than the rotated box, but it still contains everything.
bool IsInsideFrustum(Primitive primitive, float4x4 model)
{
    float3 localCenter = (primitive.boundsMin + primitive.boundsMax) * 0.5;
    float3 localExtents = (primitive.boundsMax - primitive.boundsMin) * 0.5;
    float3 center = mul(model, float4(localCenter, 1.0)).xyz;
    float3 extents = mul(abs((float3x3)model), localExtents);

    for (uint i = 0; i < 6; i++)
    {
        float4 plane = constants.frame->frustumPlanes[i];
        // How far the box reaches towards the plane's normal: the box's "radius" in that direction.
        float radius = dot(extents, abs(plane.xyz));
        if (dot(plane.xyz, center) + plane.w < -radius)
            return false;
    }
    return true;
}

[shader("compute")]
[numthreads(groupSize, 1, 1)]
void main(uint3 threadId: SV_DispatchThreadID)
{
    uint drawIndex = threadId.x;
    // The last group runs past the end unless drawCount is a multiple of the group size.
    if (drawIndex >= constants.drawCount)
        return;

    Draw draw = constants.draws[drawIndex];
    Primitive primitive = constants.primitives[draw.primitiveIndex];

    DrawIndexedIndirectCommand command;
    command.indexCount = primitive.indexCount;
    command.instanceCount = 1;
    command.firstIndex = primitive.firstIndex;
    command.vertexOffset = primitive.vertexOffset;
    // The graphics shaders read it back as SV_StartInstanceLocation to find their Draw.
    command.firstInstance = drawIndex;

    // Things outside the camera can still cast shadows into it, so the shadow passes draw everything.
    constants.shadowCommands[drawIndex] = command;

    // A culled draw stays in the list but draws zero indices.
    if (!IsInsideFrustum(primitive, constants.transforms[draw.transformIndex].model))
        command.indexCount = 0;
    constants.cameraCommands[drawIndex] = command;
}
