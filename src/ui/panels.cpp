#include "ui/panels.h"

#include <IconsFontAwesome6.h>

#include "profiling/benchmark.h"
#include "render/anti_aliasing.h"
#include "render/draw_command_pass.h"
#include "render/shadow_pass.h"
#include "render/ssao_pass.h"
#include "render/tonemap_pass.h"
#include "scene/camera.h"
#include "scene/light.h"
#include "scene/scene.h"
#include "ui/viewport_target.h"
#include "vk/gpu_timer.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string>

ViewportPanelState drawViewportPanel(ImGuiID dockspace, const ViewportTarget& viewport)
{
    ViewportPanelState state;

    ImGui::SetNextWindowDockID(dockspace, ImGuiCond_FirstUseEver);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0.0f, 0.0f});
    if (ImGui::Begin(ICON_FA_CUBE " Viewport###Viewport"))
    {
        const ImVec2 available = ImGui::GetContentRegionAvail();
        state.requestedExtent = VkExtent2D{.width = static_cast<uint32_t>(std::max(available.x, 0.0f)),
                                           .height = static_cast<uint32_t>(std::max(available.y, 0.0f))};
        // Normally the image matches the panel. When it's rendered at a fixed size instead (the benchmark), it's
        // scaled to fit and keeps its aspect ratio.
        const VkExtent2D extent = viewport.extent();
        const ImVec2 imageSize{static_cast<float>(extent.width), static_cast<float>(extent.height)};
        const float scale = std::min({available.x / imageSize.x, available.y / imageSize.y, 1.0f});
        ImGui::Image(viewport.texture(), ImVec2{imageSize.x * scale, imageSize.y * scale});
        state.hovered = ImGui::IsItemHovered();
    }
    ImGui::End();
    ImGui::PopStyleVar();

    return state;
}

void drawStatsPanel(const Scene& scene, const ViewportTarget& viewport, const Camera& camera,
                    std::span<const GpuTiming> gpuTimings, float cpuRecordMilliseconds, const Benchmark& benchmark,
                    const VisibleDrawCounts& visibleDrawCounts)
{
    const ImGuiIO& io = ImGui::GetIO();
    ImGui::Begin(ICON_FA_CHART_SIMPLE " Stats###Stats");
    ImGui::Text("%.2f ms (%.0f FPS)", 1000.0f / io.Framerate, io.Framerate);
    ImGui::Text("Viewport: %u x %u", viewport.extent().width, viewport.extent().height);
    if (benchmark.running())
        ImGui::ProgressBar(benchmark.progress(), ImVec2{-1.0f, 0.0f}, benchmark.currentView().name);

    ImGui::Separator();
    ImGui::Text("CPU record %5.2f ms", cpuRecordMilliseconds);
    ImGui::Text("GPU time");
    for (const GpuTiming& timing : gpuTimings)
        ImGui::Text("  %-8s %5.2f ms", timing.name, timing.milliseconds);
    ImGui::Separator();
    ImGui::Text("Draws: %u visible / %zu", visibleDrawCounts.camera, scene.draws().size());
    const auto& cascades = visibleDrawCounts.cascades;
    ImGui::Text("Cascade draws: %u / %u / %u / %u", cascades[0], cascades[1], cascades[2], cascades[3]);
    ImGui::Text("Primitives: %zu", scene.primitives().size());
    ImGui::Text("Vertices: %zu", static_cast<size_t>(scene.vertexCount()));
    ImGui::Text("Indices: %zu", static_cast<size_t>(scene.indexCount()));
    ImGui::Separator();
    const glm::vec3 position = camera.worldPosition();
    ImGui::Text("Camera: %.2f, %.2f, %.2f", position.x, position.y, position.z);
    ImGui::Text("Yaw %.1f, pitch %.1f", glm::degrees(camera.yawRadians()), glm::degrees(camera.pitchRadians()));
    ImGui::End();
}

void drawLightPanel(DirectionalLight& light)
{
    ImGui::Begin(ICON_FA_SUN " Light###Light");
    ImGui::SliderAngle("Azimuth", &light.azimuthRadians, -180.0f, 180.0f);
    ImGui::SliderAngle("Elevation", &light.elevationRadians, -90.0f, 90.0f);
    ImGui::ColorEdit3("Color", &light.color.x);
    ImGui::SliderFloat("Intensity", &light.intensity, 0.0f, 10.0f);
    ImGui::End();
}

void drawShadowPanel(ShadowSettings& settings)
{
    ImGui::Begin(ICON_FA_MOON " Shadows###Shadows");
    ImGui::SliderFloat("Constant bias", &settings.constantBias, 0.0f, 10000.0f, "%.0f", ImGuiSliderFlags_Logarithmic);
    ImGui::SliderFloat("Slope bias", &settings.slopeBias, 0.0f, 10.0f, "%.2f");
    ImGui::SliderFloat("Normal offset", &settings.normalOffset, 0.0f, 5.0f, "%.2f texels");
    ImGui::Separator();
    ImGui::SliderFloat("Distance", &settings.distance, 5.0f, 100.0f, "%.0f m");
    ImGui::SliderFloat("Split lambda", &settings.splitLambda, 0.0f, 1.0f, "%.2f");
    ImGui::Checkbox("Show cascades", &settings.showCascades);
    ImGui::End();
}

void drawSsaoPanel(SsaoSettings& settings)
{
    ImGui::Begin(ICON_FA_CIRCLE_HALF_STROKE " SSAO###SSAO");
    ImGui::Checkbox("Enabled", &settings.enabled);
    ImGui::SliderFloat("Radius", &settings.radius, 0.05f, 2.0f, "%.2f m");
    ImGui::SliderFloat("Bias", &settings.bias, 0.0f, 0.1f, "%.3f m");
    int samples = static_cast<int>(settings.sampleCount);
    if (ImGui::SliderInt("Samples", &samples, 1, static_cast<int>(SsaoPass::maxSampleCount)))
        settings.sampleCount = static_cast<uint32_t>(samples);
    ImGui::SliderFloat("Power", &settings.power, 0.5f, 4.0f, "%.2f");
    ImGui::Checkbox("Range check", &settings.rangeCheck);
    ImGui::Checkbox("Noise", &settings.useNoise);
    ImGui::Checkbox("Blur", &settings.blur);
    ImGui::End();
}

void drawTonemapPanel(TonemapSettings& settings)
{
    constexpr auto tonemapperNames =
        std::to_array<const char*>({"Exponential", "Reinhard", "ACES", "AgX", "Khronos PBR Neutral"});

    ImGui::Begin(ICON_FA_CAMERA " Tonemapping###Tonemapping");
    int tonemapper = static_cast<int>(settings.tonemapper);
    if (ImGui::Combo("Tonemapper", &tonemapper, tonemapperNames.data(), static_cast<int>(tonemapperNames.size())))
        settings.tonemapper = static_cast<Tonemapper>(tonemapper);
    ImGui::SliderFloat("Exposure", &settings.exposure, 0.01f, 10.0f, "%.2f", ImGuiSliderFlags_Logarithmic);

    constexpr auto viewNames = std::to_array<const char*>({"Lit", "Normals", "Motion vectors", "SSAO", "SSAO (raw)"});
    int view = static_cast<int>(settings.view);
    if (ImGui::Combo("View", &view, viewNames.data(), static_cast<int>(viewNames.size())))
        settings.view = static_cast<ViewportView>(view);
    if (settings.view == ViewportView::MotionVectors)
        ImGui::SliderFloat("Motion scale", &settings.motionScale, 1.0f, 500.0f, "%.0f", ImGuiSliderFlags_Logarithmic);
    ImGui::End();
}

void drawAntiAliasingPanel(AntiAliasingSettings& settings, VkSampleCountFlags supportedSampleCounts)
{
    constexpr auto modeNames = std::to_array<const char*>({"None", "FXAA", "MSAA"});

    ImGui::Begin(ICON_FA_WAND_MAGIC_SPARKLES " Anti-aliasing###Anti-aliasing");
    int mode = static_cast<int>(settings.mode);
    if (ImGui::Combo("Mode", &mode, modeNames.data(), static_cast<int>(modeNames.size())))
        settings.mode = static_cast<AntiAliasingMode>(mode);
    if (settings.mode == AntiAliasingMode::Fxaa)
        ImGui::SliderFloat("Subpixel strength", &settings.fxaa.subpixelStrength, 0.0f, 1.0f, "%.2f");
    if (settings.mode == AntiAliasingMode::Msaa)
    {
        for (const VkSampleCountFlagBits count : {VK_SAMPLE_COUNT_2_BIT, VK_SAMPLE_COUNT_4_BIT, VK_SAMPLE_COUNT_8_BIT})
        {
            if (!(supportedSampleCounts & count))
                continue;
            const std::string label = std::format("{}x", static_cast<uint32_t>(count));
            if (ImGui::RadioButton(label.c_str(), settings.msaaSampleCount == count))
                settings.msaaSampleCount = count;
            ImGui::SameLine();
        }
        ImGui::NewLine();
        ImGui::Checkbox("HDR-weighted resolve", &settings.msaaWeightedResolve);
    }
    ImGui::End();
}

void drawCullingPanel(CullingSettings& settings)
{
    ImGui::Begin(ICON_FA_EYE " Culling###Culling");
    ImGui::Checkbox("Freeze culling", &settings.freeze);
    ImGui::End();
}
