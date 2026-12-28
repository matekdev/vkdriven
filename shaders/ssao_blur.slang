import scene_data;

struct SsaoBlurConstants
{
    FrameData* frame;
    uint ssaoTextureIndex;
    uint depthTextureIndex;
    uint blur;
};

[[vk::push_constant]] SsaoBlurConstants constants;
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

float LinearDepth(float rawDepth)
{
    float4 view = mul(constants.frame->inverseProjection, float4(0.0, 0.0, rawDepth, 1.0));
    return -view.z / view.w;
}

[shader("fragment")]
float main(VSOutput input)
{
    Sampler2D ssaoTexture = textures[constants.ssaoTextureIndex];
    if (constants.blur == 0)
        return ssaoTexture.Sample(input.UV).r;

    Sampler2D depthTexture = textures[constants.depthTextureIndex];
    float centerRawDepth = depthTexture.Sample(input.UV).r;
    if (centerRawDepth == 0.0)
        return 1.0;

    float centerDepth = LinearDepth(centerRawDepth);
    float depthSigma = 0.05 + centerDepth * 0.02;
    float invTwoSigmaSq = 1.0 / (2.0 * depthSigma * depthSigma);

    float2 size;
    ssaoTexture.GetDimensions(size.x, size.y);
    float2 texelSize = 1.0 / size;

    float sum = 0.0;
    float totalWeight = 0.0;
    for (int y = -2; y <= 2; y++)
    {
        float wy = abs(y) == 2 ? 0.5 : 1.0;
        for (int x = -2; x <= 2; x++)
        {
            float wx = abs(x) == 2 ? 0.5 : 1.0;
            float2 sampleUv = input.UV + float2(x, y) * texelSize;
            float sampleRawDepth = depthTexture.Sample(sampleUv).r;
            if (sampleRawDepth == 0.0)
                continue;

            float depthDelta = LinearDepth(sampleRawDepth) - centerDepth;
            float weight = wx * wy * exp(-(depthDelta * depthDelta) * invTwoSigmaSq);
            sum += ssaoTexture.Sample(sampleUv).r * weight;
            totalWeight += weight;
        }
    }
    return sum / max(totalWeight, 0.0001);
}
