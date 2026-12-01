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
    // listCount lists of drawCount slots each, back to back, and one count per list.
    DrawIndexedIndirectCommand* commands;
    uint* counts;
    uint drawCount;
};

[[vk::push_constant]] DrawCommandConstants constants;

static const uint groupSize = 64;
static const uint cascadeCount = 4;
// Must match DrawCommandPass's list order: the camera's list, then one per shadow cascade.
static const uint cameraList = 0;
static const uint firstCascadeList = 1;

// A box in world space, as its center and half-size.
struct Bounds
{
    float3 center;
    float3 extents;
};

// Moves the local-space box into world space. The world box is axis-aligned again, so it's a little bigger than
// the rotated box, but it still contains everything.
Bounds WorldBounds(Primitive primitive, float4x4 model)
{
    float3 localCenter = (primitive.boundsMin + primitive.boundsMax) * 0.5;
    float3 localExtents = (primitive.boundsMax - primitive.boundsMin) * 0.5;
    Bounds bounds;
    bounds.center = mul(model, float4(localCenter, 1.0)).xyz;
    bounds.extents = mul(abs((float3x3)model), localExtents);
    return bounds;
}

bool IsInsideFrustum(Bounds bounds, float4 planes[6])
{
    for (uint i = 0; i < 6; i++)
    {
        // How far the box reaches towards the plane's normal: the box's "radius" in that direction.
        float radius = dot(bounds.extents, abs(planes[i].xyz));
        if (dot(planes[i].xyz, bounds.center) + planes[i].w < -radius)
            return false;
    }
    return true;
}

// Takes the next free slot in the list. The counts start each frame at zero, so once every thread has run each
// holds how many commands its list has, packed from the start. Slots go to whichever thread gets there first, so
// the order changes from frame to frame.
void Append(uint list, DrawIndexedIndirectCommand command)
{
    uint slot;
    InterlockedAdd(constants.counts[list], 1, slot);
    constants.commands[list * constants.drawCount + slot] = command;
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
    Bounds bounds = WorldBounds(primitive, constants.transforms[draw.transformIndex].model);

    DrawIndexedIndirectCommand command;
    command.indexCount = primitive.indexCount;
    command.instanceCount = 1;
    command.firstIndex = primitive.firstIndex;
    command.vertexOffset = primitive.vertexOffset;
    // The graphics shaders read it back as SV_StartInstanceLocation to find their Draw.
    command.firstInstance = drawIndex;

    if (IsInsideFrustum(bounds, constants.frame->cameraFrustumPlanes))
        Append(cameraList, command);

    // Each cascade's light box is exactly what its shadow map renders, so anything outside it would be clipped
    // anyway. Casters between the camera's view and the light are inside it: the box reaches back toward the light.
    for (uint cascade = 0; cascade < cascadeCount; cascade++)
    {
        if (IsInsideFrustum(bounds, constants.frame->cascadeFrustumPlanes[cascade]))
            Append(firstCascadeList + cascade, command);
    }
}
