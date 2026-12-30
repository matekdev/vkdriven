import common;

struct VSOutput
{
    float4 Pos : SV_POSITION;
    nointerpolation uint DrawIndex;
    float4 CurrentClip;
    float4 PreviousClip;
    float3 ViewNormal;
    float2 UV;
};

struct PSOutput
{
    float4 Normal : SV_Target0;
    float2 Motion : SV_Target1;
};

[shader("vertex")]
VSOutput main(VSInput input, uint drawIndex: SV_StartInstanceLocation)
{
    Draw draw = constants.draws[drawIndex];
    Transform transform = constants.transforms[draw.transformIndex];
    float4 worldPos = mul(transform.model, float4(input.Pos, 1.0));

    VSOutput output;
    output.DrawIndex = drawIndex;
    output.Pos = ClipPosition(input.Pos, transform);
    output.CurrentClip = output.Pos;
    // The scene doesn't animate, so only the camera moves the point: same world position, last frame's camera.
    output.PreviousClip = mul(constants.frame->previousViewProjection, worldPos);
    float3 worldNormal = mul((float3x3)transform.normal, input.Normal);
    output.ViewNormal = mul((float3x3)constants.frame->view, worldNormal);
    output.UV = input.UV;
    return output;
}

// How much of the pixel an alpha-masked surface covers, from 0 to 1. Raw alpha fades out over many pixels up close,
// which would leave the edges see-through, so it's rescaled to go from 0 to 1 within one pixel around the cutoff.
float MaskCoverage(float alpha, float alphaCutoff)
{
    float alphaChangePerPixel = max(fwidth(alpha), 0.0001);
    if (alphaCutoff == 0.0)
        return 1.0;
    return saturate((alpha - alphaCutoff) / alphaChangePerPixel + 0.5);
}

// Alpha-masked surfaces cut their holes here. The scene pass's EQUAL test then only shades what's left.
[shader("fragment")]
PSOutput main(VSOutput input, bool isFrontFace : SV_IsFrontFace)
{
    Draw draw = constants.draws[input.DrawIndex];
    Material material = constants.materials[draw.materialIndex];
    float alpha = material.baseColorFactor.a * textures[material.baseColorTextureIndex].Sample(input.UV).a;
    float coverage = MaskCoverage(alpha, material.alphaCutoff);
    // Without samples to spread the coverage over, the pixel is either in or out. 0.5 is right at the cutoff.
    if (constants.frame->alphaToCoverage == 0 && coverage < 0.5)
        discard;

    // The divide has to happen per pixel, not per vertex, so the clip positions are interpolated undivided.
    float2 currentNdc = input.CurrentClip.xy / input.CurrentClip.w;
    float2 previousNdc = input.PreviousClip.xy / input.PreviousClip.w;

    float3 viewNormal = normalize(input.ViewNormal);
    if (!isFrontFace)
        viewNormal = -viewNormal;

    PSOutput output;
    // The fixed-function alpha-to-coverage step reads alpha from the first color output.
    output.Normal = float4(viewNormal, coverage);
    // In UV units: where this pixel was last frame is uv - motion.
    output.Motion = (currentNdc - previousNdc) * 0.5;
    return output;
}
