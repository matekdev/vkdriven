// The GPU data shared by the graphics and compute shaders. Each struct must match its C++ counterpart.
module scene_data;

// FrameData in src/render/scene_pass.h.
public struct FrameData
{
    public float4x4 view;
    public float4x4 projection;
    public float4x4 inverseProjection;
    public float4 directionToLight;
    public float4 cameraPosition;
    public float4 lightRadiance;
    public float4x4 lightViewProjections[4];
    public float4 cascadeSplitDepths;
    public float4 cascadeTexelSizes;
    public uint shadowMapTextureIndex;
    public float normalOffset;
    public uint showCascades;
    public uint environmentTextureIndex;
    public float4x4 previousViewProjection;
    public float4 cameraFrustumPlanes[6];
    public float4 cascadeFrustumPlanes[4][6];
    public uint ssaoTextureIndex;
    public uint alphaToCoverage;
    public uint2 padding;
};

// The rest are in src/scene/scene.h.
public struct Material
{
    public float4 baseColorFactor;
    public uint baseColorTextureIndex;
    public uint metallicRoughnessTextureIndex;
    public float metallicFactor;
    public float roughnessFactor;
    public float alphaCutoff;
    public uint normalTextureIndex;
    public float normalScale;
    public uint padding;
};

public struct Primitive
{
    public float3 boundsMin;
    public uint firstIndex;
    public float3 boundsMax;
    public uint indexCount;
    public int vertexOffset;
    public uint materialIndex;
    public uint2 padding;
};

public struct Draw
{
    public uint primitiveIndex;
    public uint materialIndex;
    public uint transformIndex;
};

public struct Transform
{
    public float4x4 model;
    public float4x4 normal;
};
