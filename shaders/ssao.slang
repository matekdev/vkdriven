import scene_data;

struct SsaoConstants
{
    FrameData* frame;
    float4* kernel;
    uint depthTextureIndex;
    uint normalTextureIndex;
    uint noiseTextureIndex;
    float radius;
    float bias;
    uint sampleCount;
    float power;
    uint rangeCheck;
    uint useNoise;
};

[[vk::push_constant]] SsaoConstants constants;
[[vk::binding(0, 0)]] Sampler2D textures[];

struct VSOutput
{
    float4 Pos : SV_POSITION;
    float2 UV;
};

[shader("vertex")]
VSOutput main(uint vertexID : SV_VulkanVertexID)
{
    VSOutput output;
    output.UV = float2((vertexID << 1) & 2, vertexID & 2);
    output.Pos = float4(output.UV * 2.0 - 1.0, 0.0, 1.0);
    return output;
}

float3 ViewPosition(float2 uv, float depth)
{
    float2 ndc = uv * 2.0 - 1.0;
    float4 view = mul(constants.frame->inverseProjection, float4(ndc, depth, 1.0));
    return view.xyz / view.w;
}

[shader("fragment")]
float main(VSOutput input)
{
    float depth = textures[constants.depthTextureIndex].Sample(input.UV).r;
    if (depth == 0.0)
        return 1.0;

    float3 normal = textures[constants.normalTextureIndex].Sample(input.UV).xyz;
    if (dot(normal, normal) < 0.0001)
        return 1.0;
    normal = normalize(normal);

    float3 viewPos = ViewPosition(input.UV, depth);

    float3 reference = abs(normal.x) < 0.999 ? float3(1.0, 0.0, 0.0) : float3(0.0, 1.0, 0.0);
    float3 baseTangent = normalize(reference - normal * dot(reference, normal));
    float3 baseBitangent = cross(normal, baseTangent);

    float2 rotation = constants.useNoise != 0
        ? textures[constants.noiseTextureIndex].Sample(input.Pos.xy / 4.0).xy
        : float2(1.0, 0.0);
    float3 tangent = baseTangent * rotation.x + baseBitangent * rotation.y;
    float3 bitangent = -baseTangent * rotation.y + baseBitangent * rotation.x;

    float effectiveBias = constants.bias * max(1.0, -viewPos.z * 0.2);

    float occlusion = 0.0;
    for (uint i = 0; i < constants.sampleCount; i++)
    {
        float3 sample = constants.kernel[i].xyz;
        float3 offset = tangent * sample.x + bitangent * sample.y + normal * sample.z;
        float3 samplePos = viewPos + offset * constants.radius;

        float4 clip = mul(constants.frame->projection, float4(samplePos, 1.0));
        float2 sampleUv = (clip.xy / clip.w) * 0.5 + 0.5;
        if (sampleUv.x < 0.0 || sampleUv.x > 1.0 || sampleUv.y < 0.0 || sampleUv.y > 1.0)
            continue;

        float sampleRawDepth = textures[constants.depthTextureIndex].Sample(sampleUv).r;
        if (sampleRawDepth == 0.0)
            continue;

        float3 occluderPos = ViewPosition(sampleUv, sampleRawDepth);
        float surfaceDepth = -occluderPos.z;
        float sampleDepth = -samplePos.z;
        if (surfaceDepth < sampleDepth - effectiveBias)
        {
            float rangeWeight = constants.rangeCheck != 0
                ? smoothstep(0.0, 1.0, constants.radius / max(abs(viewPos.z - occluderPos.z), 0.0001))
                : 1.0;
            occlusion += rangeWeight;
        }
    }

    float ao = 1.0 - occlusion / float(constants.sampleCount);
    return pow(saturate(ao), constants.power);
}
