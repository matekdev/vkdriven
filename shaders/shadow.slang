import common;

struct VSOutput
{
    float4 Pos : SV_POSITION;
    nointerpolation uint DrawIndex;
    float2 UV;
};

[shader("vertex")]
VSOutput main(VSInput input, uint drawIndex: SV_StartInstanceLocation)
{
    Draw draw = constants.draws[drawIndex];
    Transform transform = constants.transforms[draw.transformIndex];

    VSOutput output;
    output.DrawIndex = drawIndex;
    float4x4 lightViewProjection = constants.frame->lightViewProjections[constants.cascadeIndex];
    output.Pos = mul(lightViewProjection, mul(transform.model, float4(input.Pos, 1.0)));
    output.UV = input.UV;
    return output;
}

// Alpha-masked surfaces (Sponza's plants and chains) cut the same holes into the shadow map as into the scene.
[shader("fragment")]
void main(VSOutput input)
{
    Draw draw = constants.draws[input.DrawIndex];
    Material material = constants.materials[draw.materialIndex];
    float alpha = material.baseColorFactor.a * textures[material.baseColorTextureIndex].Sample(input.UV).a;
    if (alpha < material.alphaCutoff)
        discard;
}
