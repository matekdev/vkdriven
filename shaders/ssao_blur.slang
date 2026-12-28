struct SsaoBlurConstants
{
    uint ssaoTextureIndex;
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

[shader("fragment")]
float main(VSOutput input)
{
    Sampler2D ssaoTexture = textures[constants.ssaoTextureIndex];
    if (constants.blur == 0)
        return ssaoTexture.Sample(input.UV).r;

    float2 size;
    ssaoTexture.GetDimensions(size.x, size.y);
    float2 texelSize = 1.0 / size;

    float sum = 0.0;
    for (int y = -2; y < 2; y++)
    {
        for (int x = -2; x < 2; x++)
            sum += ssaoTexture.Sample(input.UV + float2(x, y) * texelSize).r;
    }
    return sum / 16.0;
}
