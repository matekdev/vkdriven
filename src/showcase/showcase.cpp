#include "showcase/showcase.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <span>

namespace
{

constexpr float cutFadeSeconds = 0.4f;
constexpr float captionDelaySeconds = 0.3f;
constexpr float captionFadeSeconds = 0.5f;

ShowcaseSettings baseSettings()
{
    ShowcaseSettings settings;
    settings.light = {.azimuthRadians = glm::radians(20.0f),
                      .elevationRadians = glm::radians(62.0f),
                      .color = {1.0f, 0.93f, 0.82f},
                      .intensity = 2.0f};
    settings.tonemap.exposure = 10.0f;
    settings.tonemap.tonemapper = Tonemapper::Agx;
    settings.antiAliasing.mode = AntiAliasingMode::Msaa;
    return settings;
}

void sweepSun(ShowcaseSettings& settings, float progress)
{
    settings.light.azimuthRadians = glm::radians(std::lerp(-8.0f, 14.0f, progress));
    settings.light.elevationRadians = glm::radians(std::lerp(48.0f, 78.0f, progress));
}

// Comes over the wall opposite the curtains, so the light rakes across their folds.
void sweepSunAcrossCurtains(ShowcaseSettings& settings, float progress)
{
    settings.light.azimuthRadians = glm::radians(std::lerp(15.0f, 75.0f, progress));
    settings.light.elevationRadians = glm::radians(std::lerp(62.0f, 72.0f, progress));
}

const std::vector<ShowcaseShot>& shots()
{
    static const std::vector<ShowcaseShot> list{
        {.title = "vkdriven",
         .description = "GPU-driven Vulkan 1.3 renderer",
         .seconds = 10.0f,
         .path = {{0.0f, {-7.5f, 7.5f, -0.3f}, {0.0f, 4.5f, -0.3f}},
                  {5.0f, {-4.5f, 4.2f, -0.7f}, {4.0f, 2.8f, -0.1f}},
                  {10.0f, {0.5f, 1.8f, -0.2f}, {9.0f, 1.8f, -0.3f}}},
         .titleCard = true},
        {.title = "Physically based shading",
         .description = "Cook-Torrance GGX, metallic-roughness materials, normal mapping",
         .seconds = 9.0f,
         .path = {{0.0f, {-6.5f, 1.3f, 0.3f}, {-3.8f, 1.5f, -2.3f}},
                  {4.5f, {-3.6f, 1.5f, 0.2f}, {-1.4f, 1.4f, -2.3f}},
                  {9.0f, {-0.4f, 1.8f, 0.1f}, {2.4f, 1.3f, -2.2f}}},
         .animate = sweepSunAcrossCurtains},
        {.title = "Cascaded shadow maps",
         .description = "4 cascades, 3x3 PCF, texel snapping, normal-offset bias",
         .seconds = 13.0f,
         .path = {{0.0f, {-7.6f, 3.6f, -0.9f}, {0.0f, 0.4f, 0.0f}},
                  {6.5f, {-6.0f, 3.0f, -0.3f}, {1.5f, 0.6f, -0.2f}},
                  {13.0f, {-4.0f, 2.6f, 0.4f}, {3.5f, 0.8f, -0.4f}}},
         .steps = {{0.0f, "Off", [](ShowcaseSettings& settings) { settings.shadows.distance = 0.2f; }},
                   {3.0f, "On", [](ShowcaseSettings& settings) { settings.shadows = {}; }},
                   {9.0f, "Cascades", [](ShowcaseSettings& settings) { settings.shadows.showCascades = true; }}},
         .animate = sweepSun},
        {.title = "Screen-space ambient occlusion",
         .description = "Hemisphere kernel, rotation noise, depth-aware blur",
         .seconds = 14.0f,
         .path = {{0.0f, {-6.5f, 1.6f, -3.9f}, {0.0f, 1.2f, -3.3f}}, {14.0f, {-3.5f, 1.5f, -3.7f}, {3.0f, 1.2f, -3.4f}}},
         .steps = {{0.0f, "Off",
                    [](ShowcaseSettings& settings)
                    {
                        settings.tonemap.exposure = 24.0f;
                        settings.ssao.power = 2.5f;
                        settings.ssao.enabled = false;
                    }},
                   {2.5f, "On", [](ShowcaseSettings& settings) { settings.ssao.enabled = true; }},
                   {5.0f, "Off", [](ShowcaseSettings& settings) { settings.ssao.enabled = false; }},
                   {7.0f, "On", [](ShowcaseSettings& settings) { settings.ssao.enabled = true; }},
                   {9.5f, "Raw AO", [](ShowcaseSettings& settings) { settings.tonemap.view = ViewportView::SsaoRaw; }},
                   {11.75f, "Blurred AO",
                    [](ShowcaseSettings& settings) { settings.tonemap.view = ViewportView::Ssao; }}}},
        {.title = "Depth prepass",
         .description = "Depth, view-space normals and motion vectors",
         .seconds = 9.0f,
         .path = {{0.0f, {6.5f, 2.2f, 0.8f}, {-1.0f, 1.8f, -1.0f}},
                  {4.5f, {4.0f, 2.0f, 0.3f}, {-4.0f, 1.8f, -0.3f}},
                  {9.0f, {1.0f, 1.8f, -0.6f}, {-7.0f, 1.8f, 0.6f}}},
         .steps = {{0.0f, "Lit", [](ShowcaseSettings&) {}},
                   {2.5f, "Normals", [](ShowcaseSettings& settings) { settings.tonemap.view = ViewportView::Normals; }},
                   {5.75f, "Motion vectors",
                    [](ShowcaseSettings& settings) { settings.tonemap.view = ViewportView::MotionVectors; }}}},
        {.title = "Anti-aliasing",
         .description = "FXAA, or MSAA with alpha-to-coverage and an HDR-weighted resolve",
         .seconds = 12.0f,
         .path = {{0.0f, {-3.0f, 2.2f, 0.4f}, {1.5f, 5.2f, -2.0f}}, {12.0f, {-2.5f, 2.2f, 0.3f}, {2.0f, 5.2f, -2.0f}}},
         .steps = {{0.0f, "None",
                    [](ShowcaseSettings& settings) { settings.antiAliasing.mode = AntiAliasingMode::None; }},
                   {4.0f, "FXAA",
                    [](ShowcaseSettings& settings) { settings.antiAliasing.mode = AntiAliasingMode::Fxaa; }},
                   {8.0f, "MSAA 4x",
                    [](ShowcaseSettings& settings) { settings.antiAliasing.mode = AntiAliasingMode::Msaa; }}},
         .magnifierCenter = glm::vec2{0.6f, 0.33f}},
        {.title = "HDR tonemapping",
         .description = "One HDR image, five tone curves",
         .seconds = 12.5f,
         .path = {{0.0f, {5.5f, 5.0f, -0.6f}, {-3.0f, 3.2f, -0.2f}}, {12.5f, {3.0f, 4.0f, 0.1f}, {-6.0f, 2.8f, -0.3f}}},
         .steps = {{0.0f, "Exponential",
                    [](ShowcaseSettings& settings) { settings.tonemap.tonemapper = Tonemapper::Exponential; }},
                   {2.5f, "Reinhard",
                    [](ShowcaseSettings& settings) { settings.tonemap.tonemapper = Tonemapper::Reinhard; }},
                   {5.0f, "ACES", [](ShowcaseSettings& settings) { settings.tonemap.tonemapper = Tonemapper::Aces; }},
                   {7.5f, "AgX", [](ShowcaseSettings& settings) { settings.tonemap.tonemapper = Tonemapper::Agx; }},
                   {10.0f, "PBR Neutral",
                    [](ShowcaseSettings& settings) { settings.tonemap.tonemapper = Tonemapper::PbrNeutral; }}}},
        {.title = "GPU frustum culling",
         .description = "Compute-built indirect draws. Freeze the frustum, then step outside it",
         .seconds = 14.0f,
         .path = {{0.0f, {-0.8f, 1.6f, -0.2f}, {-0.6f, 1.6f, -2.2f}},
                  {3.0f, {-0.4f, 1.6f, -0.2f}, {-0.2f, 1.6f, -2.2f}},
                  {7.0f, {-4.5f, 3.4f, -0.2f}, {0.5f, 2.0f, -0.6f}},
                  {14.0f, {-7.0f, 4.8f, -0.3f}, {0.5f, 2.0f, -0.3f}}},
         .steps = {{0.0f, "Live", [](ShowcaseSettings&) {}},
                   {3.0f, "Frozen", [](ShowcaseSettings& settings) { settings.culling.freeze = true; }},
                   {10.0f, "Live", [](ShowcaseSettings& settings) { settings.culling.freeze = false; }}},
         .showDrawCounts = true},
        {.title = "vkdriven",
         .description = "github.com/matekdev/vkdriven",
         .seconds = 9.0f,
         .path = {{0.0f, {6.0f, 1.6f, -0.2f}, {-3.0f, 2.2f, -0.3f}},
                  {4.5f, {4.5f, 3.6f, -0.4f}, {-4.0f, 3.4f, -0.3f}},
                  {9.0f, {5.5f, 6.8f, -0.3f}, {-4.0f, 5.0f, -0.3f}}},
         .titleCard = true},
    };
    return list;
}

// The speed to pass through a key at, so the camera glides through it instead of stopping.
glm::vec3 keyVelocity(std::span<const ShowcaseCameraKey> path, size_t index, glm::vec3 ShowcaseCameraKey::*point)
{
    const ShowcaseCameraKey& before = path[index == 0 ? 0 : index - 1];
    const ShowcaseCameraKey& after = path[std::min(index + 1, path.size() - 1)];
    return (after.*point - before.*point) / (after.seconds - before.seconds);
}

// Cubic Hermite spline through the keys.
glm::vec3 samplePath(std::span<const ShowcaseCameraKey> path, float seconds, glm::vec3 ShowcaseCameraKey::*point)
{
    const auto next = std::ranges::upper_bound(path, seconds, {}, &ShowcaseCameraKey::seconds);
    const size_t end = std::clamp<size_t>(static_cast<size_t>(std::distance(path.begin(), next)), 1, path.size() - 1);
    const size_t start = end - 1;

    const float duration = path[end].seconds - path[start].seconds;
    const float t = (seconds - path[start].seconds) / duration;
    const float t2 = t * t;
    const float t3 = t2 * t;
    return (2.0f * t3 - 3.0f * t2 + 1.0f) * path[start].*point +
           (t3 - 2.0f * t2 + t) * duration * keyVelocity(path, start, point) +
           (3.0f * t2 - 2.0f * t3) * path[end].*point + (t3 - t2) * duration * keyVelocity(path, end, point);
}

ShowcaseFrame sampleShot(const ShowcaseShot& shot, float seconds)
{
    ShowcaseFrame frame{.shot = shot, .settings = baseSettings()};
    if (shot.animate)
        shot.animate(frame.settings, seconds / shot.seconds);
    for (const ShowcaseStep& step : shot.steps)
    {
        if (seconds < step.startSeconds)
            break;
        step.apply(frame.settings);
        frame.activeLabel = step.label;
    }

    frame.cameraPosition = samplePath(shot.path, seconds, &ShowcaseCameraKey::position);
    const glm::vec3 forward =
        glm::normalize(samplePath(shot.path, seconds, &ShowcaseCameraKey::target) - frame.cameraPosition);
    frame.cameraYawRadians = std::atan2(forward.x, -forward.z);
    frame.cameraPitchRadians = std::asin(forward.y);

    const float edgeSeconds = std::min(seconds, shot.seconds - seconds);
    frame.blackOpacity = 1.0f - glm::smoothstep(0.0f, cutFadeSeconds, edgeSeconds);
    frame.captionOpacity =
        glm::smoothstep(captionDelaySeconds, captionDelaySeconds + captionFadeSeconds, edgeSeconds);
    return frame;
}

} // namespace

std::optional<ShowcaseFrame> sampleShowcase(float seconds)
{
    for (const ShowcaseShot& shot : shots())
    {
        if (seconds < shot.seconds)
            return sampleShot(shot, seconds);
        seconds -= shot.seconds;
    }
    return std::nullopt;
}
