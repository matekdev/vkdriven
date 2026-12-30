struct MsaaResolveConstants
{
    uint hdrTextureIndex;
    uint sampleCount;
    float exposure;
    uint weighted;
};

[[vk::push_constant]] MsaaResolveConstants constants;
// The same bindless array as the other passes, viewed as multisampled textures.
[[vk::binding(0, 0)]] Sampler2DMS<float4> multisampledTextures[];

// One triangle that covers the whole screen.
[shader("vertex")]
float4 main(uint vertexID : SV_VulkanVertexID) : SV_POSITION
{
    float2 uv = float2((vertexID << 1) & 2, vertexID & 2);
    return float4(uv * 2.0 - 1.0, 0.0, 1.0);
}

// A plain average lets one very bright sample outweigh the rest: the pixel still tonemaps to nearly white, and the
// edge looks jagged again. Weighting each sample by 1 / (1 + luminance) averages them roughly as they'll look after
// tonemapping, while the result stays HDR for the passes that follow.
float SampleWeight(float3 color)
{
    if (constants.weighted == 0)
        return 1.0;
    float luminance = dot(color, float3(0.2126, 0.7152, 0.0722));
    return 1.0 / (1.0 + luminance * constants.exposure);
}

[shader("fragment")]
float4 main(float4 position : SV_POSITION) : SV_TARGET
{
    int2 pixel = int2(position.xy);
    float3 sum = 0.0;
    float totalWeight = 0.0;
    for (uint i = 0; i < constants.sampleCount; i++)
    {
        float3 color = multisampledTextures[constants.hdrTextureIndex].Load(pixel, i).rgb;
        float weight = SampleWeight(color);
        sum += color * weight;
        totalWeight += weight;
    }
    return float4(sum / totalWeight, 1.0);
}
