import scene_data;

struct SsaoConstants
{
    FrameData* frame;
    uint depthTextureIndex;
    uint normalTextureIndex;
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

    float3 viewPos = ViewPosition(input.UV, depth);
    float distance = -viewPos.z;
    return saturate(1.0 - distance / 30.0);
}
