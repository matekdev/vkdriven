struct FxaaConstants
{
    uint colorTextureIndex;
    float subpixelStrength;
};

[[vk::push_constant]] FxaaConstants constants;
[[vk::binding(0, 0)]] Sampler2D textures[];

// Pixels whose local contrast is below max(EDGE_THRESHOLD_MIN, brightest neighbor * EDGE_THRESHOLD) are left alone.
static const float EDGE_THRESHOLD = 0.125;
static const float EDGE_THRESHOLD_MIN = 0.0312;

// Texels moved along the edge per search step. Later steps are coarser, so long edges stay cheap.
static const int SEARCH_STEP_COUNT = 10;
static const float SEARCH_STEPS[SEARCH_STEP_COUNT] = { 1.0, 1.5, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 4.0, 8.0 };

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

float3 SampleColor(float2 uv)
{
    return textures[constants.colorTextureIndex].SampleLevel(uv, 0.0).rgb;
}

// The input is already sRGB-encoded, so this is perceptual brightness.
float Luma(float3 color)
{
    return dot(color, float3(0.299, 0.587, 0.114));
}

float SampleLuma(float2 uv)
{
    return Luma(SampleColor(uv));
}

// Walks along the edge until the luma stops matching the edge's. Returns the distance in texels, and how far the
// luma at the end is from the edge's.
float FindEdgeEnd(float2 edgeUv, float2 edgeStep, float edgeLuma, float endThreshold, out float endLumaDelta)
{
    float distance = 0.0;
    endLumaDelta = 0.0;
    for (int i = 0; i < SEARCH_STEP_COUNT; i++)
    {
        distance += SEARCH_STEPS[i];
        endLumaDelta = SampleLuma(edgeUv + edgeStep * distance) - edgeLuma;
        if (abs(endLumaDelta) >= endThreshold)
            break;
    }
    return distance;
}

// Timothy Lottes' FXAA 3.11 (quality version): finds the edge a pixel sits on and where that edge ends, then
// resamples the image shifted across the edge by up to half a pixel, which blends the two sides.
[shader("fragment")]
float4 main(VSOutput input)
{
    float2 size;
    textures[constants.colorTextureIndex].GetDimensions(size.x, size.y);
    float2 texelSize = 1.0 / size;

    float3 centerColor = SampleColor(input.UV);
    float center = Luma(centerColor);
    float north = SampleLuma(input.UV + float2(0.0, -1.0) * texelSize);
    float south = SampleLuma(input.UV + float2(0.0, 1.0) * texelSize);
    float west = SampleLuma(input.UV + float2(-1.0, 0.0) * texelSize);
    float east = SampleLuma(input.UV + float2(1.0, 0.0) * texelSize);

    float brightest = max(center, max(max(north, south), max(west, east)));
    float darkest = min(center, min(min(north, south), min(west, east)));
    float contrast = brightest - darkest;
    if (contrast < max(EDGE_THRESHOLD_MIN, brightest * EDGE_THRESHOLD))
        return float4(centerColor, 1.0);

    float northWest = SampleLuma(input.UV + float2(-1.0, -1.0) * texelSize);
    float northEast = SampleLuma(input.UV + float2(1.0, -1.0) * texelSize);
    float southWest = SampleLuma(input.UV + float2(-1.0, 1.0) * texelSize);
    float southEast = SampleLuma(input.UV + float2(1.0, 1.0) * texelSize);

    float verticalChange = abs(northWest - 2.0 * west + southWest) + 2.0 * abs(north - 2.0 * center + south) +
                           abs(northEast - 2.0 * east + southEast);
    float horizontalChange = abs(northWest - 2.0 * north + northEast) + 2.0 * abs(west - 2.0 * center + east) +
                             abs(southWest - 2.0 * south + southEast);
    bool isHorizontalEdge = verticalChange >= horizontalChange;

    // The edge lies between this pixel and whichever neighbor across it differs the most.
    float negativeSide = isHorizontalEdge ? north : west;
    float positiveSide = isHorizontalEdge ? south : east;
    float negativeGradient = abs(negativeSide - center);
    float positiveGradient = abs(positiveSide - center);
    bool isNegativeSide = negativeGradient >= positiveGradient;

    float2 acrossEdge = isHorizontalEdge ? float2(0.0, texelSize.y) : float2(texelSize.x, 0.0);
    float2 alongEdge = isHorizontalEdge ? float2(texelSize.x, 0.0) : float2(0.0, texelSize.y);
    if (isNegativeSide)
        acrossEdge = -acrossEdge;

    float edgeLuma = 0.5 * (center + (isNegativeSide ? negativeSide : positiveSide));
    float endThreshold = 0.25 * max(negativeGradient, positiveGradient);
    float2 edgeUv = input.UV + acrossEdge * 0.5;

    float backwardLumaDelta;
    float forwardLumaDelta;
    float backwardDistance = FindEdgeEnd(edgeUv, -alongEdge, edgeLuma, endThreshold, backwardLumaDelta);
    float forwardDistance = FindEdgeEnd(edgeUv, alongEdge, edgeLuma, endThreshold, forwardLumaDelta);

    // Only shift if the luma at the nearest end moves away from this pixel's, meaning the edge steps over this pixel.
    bool isBackwardNearest = backwardDistance < forwardDistance;
    float nearestLumaDelta = isBackwardNearest ? backwardLumaDelta : forwardLumaDelta;
    bool crossesPixel = (nearestLumaDelta < 0.0) != (center < edgeLuma);
    float nearestDistance = min(backwardDistance, forwardDistance);
    float edgeShift = crossesPixel ? 0.5 - nearestDistance / (backwardDistance + forwardDistance) : 0.0;

    // Details smaller than a pixel have no edge to follow, so they shift by how much they stand out from the 3x3 average.
    float average = (2.0 * (north + south + west + east) + northWest + northEast + southWest + southEast) / 12.0;
    float subpixelContrast = smoothstep(0.0, 1.0, abs(average - center) / contrast);
    float subpixelShift = subpixelContrast * subpixelContrast * constants.subpixelStrength;

    return float4(SampleColor(input.UV + acrossEdge * max(edgeShift, subpixelShift)), 1.0);
}
