#include "app.h"

#include <imgui.h>

#include "render/shadow_cascades.h"
#include "ui/panels.h"
#include "ui/showcase_overlay.h"
#include "util/expected.h"
#include "vk/check.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <limits>
#include <print>
#include <ranges>
#include <span>
#include <vector>

namespace
{

constexpr const char* scenePath = "assets/Sponza/Sponza.gltf";
constexpr const char* pipelineCachePath = "pipeline_cache.bin";
constexpr const char* environmentPath = "assets/environment/kloofendal_48d_partly_cloudy_puresky_2k.hdr";

} // namespace

App::App(RunMode mode)
    : mode_{mode}, window_{"vkdriven", 1920, 1080, showcasing()}, instance_{"vkdriven", window_.requiredInstanceExtensions()},
      surface_{instance_, window_}, device_{instance_, surface_}, allocator_{instance_, device_},
      swapchain_{device_, surface_, window_, mode == RunMode::Interactive || mode == RunMode::Showcase,
                 mode == RunMode::Record ? VkImageUsageFlags{VK_IMAGE_USAGE_TRANSFER_SRC_BIT} : 0},
      commandPool_{device_},
      frames_{device_, allocator_, commandPool_, sizeof(FrameData)},
      scene_{orThrow(Scene::loadGltf(device_, allocator_, commandPool_, scenePath))},
      environment_{orThrow(Texture::loadHdr(device_, allocator_, commandPool_, environmentPath))},
      bindlessTextures_{device_, textureIndex(RendererTexture::Count)}, pipelineCache_{device_, pipelineCachePath},
      shaderDirectory_{VKDRIVEN_SHADER_DIR},
      drawCommandPass_{device_, allocator_, shaderCompiler_, pipelineCache_, shaderDirectory_ / "draw_commands.slang",
                       scene_},
      shadowPass_{device_,        allocator_,        shaderCompiler_,
                  pipelineCache_, bindlessTextures_, shaderDirectory_ / "shadow.slang"},
      depthPrepass_{device_, shaderCompiler_, pipelineCache_, bindlessTextures_,
                    shaderDirectory_ / "depth_prepass.slang"},
      ssaoPass_{device_,
                allocator_,
                commandPool_,
                shaderCompiler_,
                pipelineCache_,
                bindlessTextures_,
                shaderDirectory_ / "ssao.slang",
                shaderDirectory_ / "ssao_blur.slang"},
      scenePass_{device_,
                 shaderCompiler_,
                 pipelineCache_,
                 bindlessTextures_,
                 shaderDirectory_ / "scene.slang",
                 shaderDirectory_ / "skybox.slang"},
      msaaResolvePass_{device_, shaderCompiler_, pipelineCache_, bindlessTextures_,
                       shaderDirectory_ / "msaa_resolve.slang"},
      tonemapPass_{device_, shaderCompiler_, pipelineCache_, bindlessTextures_, shaderDirectory_ / "tonemap.slang"},
      fxaaPass_{device_, shaderCompiler_, pipelineCache_, bindlessTextures_, shaderDirectory_ / "fxaa.slang"},
      shaderWatcher_{shaderDirectory_},
      imgui_{
          window_, instance_, device_, pipelineCache_.handle(), FrameResources::maxFramesInFlight, swapchain_.format()},
      viewport_{allocator_, device_.depthFormat(), swapchain_.extent()}
{
    bindlessTextures_.write(scene_.textures());
    writeViewportDescriptors();
    bindlessTextures_.write(shadowPass_.descriptorInfo(), textureIndex(RendererTexture::ShadowMap));
    bindlessTextures_.write(environment_.descriptorInfo(), textureIndex(RendererTexture::Environment));
    bindlessTextures_.write(ssaoPass_.noiseDescriptorInfo(), textureIndex(RendererTexture::SsaoNoise));

    if (showcasing())
        ImGui::GetIO().IniFilename = nullptr;
    if (mode_ == RunMode::Record)
        recorder_.emplace(allocator_, swapchain_.extent());

    std::println("Loaded {}: {} meshes, {} primitives, {} vertices, {} indices, {} draws, {} transforms, {} textures",
                 scenePath, scene_.meshes().size(), scene_.primitives().size(), scene_.vertexCount(),
                 scene_.indexCount(), scene_.draws().size(), scene_.transforms().size(), scene_.textures().size());
}

App::~App()
{
    device_.waitIdle();
}

void App::run()
{
    // Gives the viewport panel a few frames to settle on its size before the benchmark records it.
    constexpr uint32_t benchmarkStartFrame = 10;
    uint32_t frameCount = 0;

    while (true)
    {
        if (mode_ == RunMode::Benchmark)
        {
            if (frameCount == benchmarkStartFrame)
                benchmark_.start();
            else if (frameCount > benchmarkStartFrame && !benchmark_.running())
                return;
            frameCount++;
        }

        if (!handleEvents())
            return;

        if (shaderWatcher_.poll() || reloadRequested_)
        {
            reloadRequested_ = false;
            drawCommandPass_.reloadShaders();
            shadowPass_.reloadShaders();
            depthPrepass_.reloadShaders();
            ssaoPass_.reloadShaders();
            scenePass_.reloadShaders();
            msaaResolvePass_.reloadShaders();
            tonemapPass_.reloadShaders();
            fxaaPass_.reloadShaders();
        }

        if (updateSwapchain_)
        {
            if (!swapchain_.recreate())
            {
                window_.waitForEvent();
                continue;
            }
            updateSwapchain_ = false;
        }

        if (showcasing() && !advanceShowcase())
        {
            if (recorder_)
            {
                device_.waitIdle();
                recorder_->finish(frames_.currentIndex());
            }
            return;
        }

        // The benchmark always renders at the same size, so results don't depend on the window or panel layout.
        const VkExtent2D viewportExtent = benchmark_.running() ? Benchmark::renderExtent : requestedViewportExtent_;
        if (viewport_.needsResize(viewportExtent))
        {
            // Earlier frames may still be rendering into or sampling the old images.
            device_.waitIdle();
            viewport_.resize(viewportExtent);
            writeViewportDescriptors();
        }
        applySampleCount();

        imgui_.beginFrame();
        drawUi();
        if (benchmark_.running())
        {
            const BenchmarkView& view = benchmark_.currentView();
            camera_.setPose(view.position, view.yawRadians, view.pitchRadians);
        }
        else if (!showcasing())
        {
            camera_.update(window_, viewportHovered_, mouseDelta_);
        }
        imgui_.endFrame();
        drawFrame();
    }
}

bool App::advanceShowcase()
{
    if (recorder_)
        showcaseSeconds_ = recorder_->seconds();
    else if (showcaseFrame_)
        // Capped so a hitch pauses the showcase instead of skipping part of it.
        showcaseSeconds_ += std::min(ImGui::GetIO().DeltaTime, 0.1f);

    std::optional<ShowcaseFrame> frame = sampleShowcase(showcaseSeconds_);
    if (!frame)
        return false;

    light_ = frame->settings.light;
    shadowSettings_ = frame->settings.shadows;
    ssaoSettings_ = frame->settings.ssao;
    tonemapSettings_ = frame->settings.tonemap;
    antiAliasingSettings_ = frame->settings.antiAliasing;
    cullingSettings_ = frame->settings.culling;
    camera_.setPose(frame->cameraPosition, frame->cameraYawRadians, frame->cameraPitchRadians);
    requestedViewportExtent_ = swapchain_.extent();
    showcaseFrame_.emplace(*frame);
    return true;
}

void App::applySampleCount()
{
    const VkSampleCountFlagBits sampleCount = antiAliasingSettings_.sampleCount();
    if (viewport_.sampleCount() == sampleCount)
        return;

    // Earlier frames may still be rendering into the old images.
    device_.waitIdle();
    viewport_.setSampleCount(sampleCount);
    writeViewportDescriptors();
    // Both passes test against the same depth image, so they have to switch together.
    depthPrepass_.setSampleCount(sampleCount);
    scenePass_.setSampleCount(sampleCount);
}

bool App::handleEvents()
{
    const WindowEvents events = window_.pollEvents();
    if (events.quitRequested)
        return false;

    if (events.resized)
        updateSwapchain_ = true;
    if (std::ranges::contains(events.keysPressed, SDLK_F5))
        reloadRequested_ = true;
    if (showcasing() && std::ranges::contains(events.keysPressed, SDLK_ESCAPE))
        return false;
    mouseDelta_ = {events.mouseDeltaX, events.mouseDeltaY};
    return true;
}

void App::drawUi()
{
    if (showcaseFrame_)
    {
        drawShowcaseOverlay(*showcaseFrame_, viewport_, visibleDrawCounts_.camera, scene_.draws().size());
        return;
    }

    const ImGuiID dockspace = ImGui::DockSpaceOverViewport();
    const ViewportPanelState viewportPanel = drawViewportPanel(dockspace, viewport_);
    if (viewportPanel.requestedExtent)
        requestedViewportExtent_ = *viewportPanel.requestedExtent;
    viewportHovered_ = viewportPanel.hovered;
    drawStatsPanel(scene_, viewport_, camera_, gpuTimings_, cpuRecordMilliseconds_, benchmark_, visibleDrawCounts_);
    drawLightPanel(light_);
    drawShadowPanel(shadowSettings_);
    drawSsaoPanel(ssaoSettings_);
    drawTonemapPanel(tonemapSettings_);
    drawAntiAliasingPanel(antiAliasingSettings_, device_.attachmentSampleCounts());
    drawCullingPanel(cullingSettings_);
}

void App::drawFrame()
{
    Frame& frame = frames_.current();

    // Wait on fence
    chk(vkWaitForFences(device_.handle(), 1, frame.inFlight.ptr(), VK_TRUE, std::numeric_limits<uint64_t>::max()));

    if (recorder_)
        recorder_->writeFrame(frames_.currentIndex());

    // The fence guarantees this frame's last timestamps are written; read them before recording resets the queries.
    // A running average keeps the numbers readable in the stats panel.
    const std::vector<GpuTiming> latestTimings = frame.gpuTimer.read();
    // Start over when the passes change, which they can do without changing how many there are.
    if (!std::ranges::equal(latestTimings, gpuTimings_, {}, &GpuTiming::name, &GpuTiming::name))
        gpuTimings_ = latestTimings;
    for (auto [smoothed, latest] : std::views::zip(gpuTimings_, latestTimings))
        smoothed.milliseconds = std::lerp(smoothed.milliseconds, latest.milliseconds, 0.05f);
    // Likewise, the culling pass has finished writing this frame's count. It's from a frame or two ago.
    visibleDrawCounts_ = drawCommandPass_.visibleDrawCounts(frames_.currentIndex());

    // Acquire next image
    const auto [acquireStatus, imageIndex] = swapchain_.acquireNextImage(frame.imageAcquired.get());
    if (acquireStatus == SwapchainStatus::OutOfDate)
    {
        updateSwapchain_ = true;
        return;
    }
    if (acquireStatus == SwapchainStatus::Suboptimal)
    {
        updateSwapchain_ = true;
    }
    chk(vkResetFences(device_.handle(), 1, frame.inFlight.ptr()));

    const auto recordStart = std::chrono::steady_clock::now();
    updateFrameData(frame);
    recordCommandBuffer(frame.commandBuffer, imageIndex, frame, frames_.currentIndex());
    const float cpuRecordMilliseconds =
        std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - recordStart).count();
    cpuRecordMilliseconds_ = std::lerp(cpuRecordMilliseconds_, cpuRecordMilliseconds, 0.05f);
    benchmark_.addFrame(latestTimings, cpuRecordMilliseconds);

    // Submit command buffer
    VkSemaphoreSubmitInfo waitSemaphoreInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                                            .semaphore = frame.imageAcquired.get(),
                                            .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT};
    VkCommandBufferSubmitInfo commandBufferSubmitInfo{.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
                                                      .commandBuffer = frame.commandBuffer};
    VkSemaphoreSubmitInfo signalSemaphoreInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                                              .semaphore = swapchain_.renderComplete(imageIndex),
                                              .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT};
    VkSubmitInfo2 submitInfo{.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
                             .waitSemaphoreInfoCount = 1,
                             .pWaitSemaphoreInfos = &waitSemaphoreInfo,
                             .commandBufferInfoCount = 1,
                             .pCommandBufferInfos = &commandBufferSubmitInfo,
                             .signalSemaphoreInfoCount = 1,
                             .pSignalSemaphoreInfos = &signalSemaphoreInfo};
    chk(vkQueueSubmit2(device_.queue(), 1, &submitInfo, frame.inFlight.get()));
    if (recorder_)
        recorder_->frameSubmitted(frames_.currentIndex());
    frames_.advance();

    // Present image
    if (swapchain_.present(device_.queue(), imageIndex) != SwapchainStatus::Optimal)
    {
        updateSwapchain_ = true;
    }
}

void App::updateFrameData(Frame& frame)
{
    const VkExtent2D extent = viewport_.extent();
    const float aspect{static_cast<float>(extent.width) / static_cast<float>(extent.height)};

    const ShadowCascades cascades = computeShadowCascades(camera_, aspect, light_.directionToLight(), shadowSettings_);

    const glm::mat4 view = camera_.view();
    const glm::mat4 projection = camera_.projection(aspect);
    const glm::mat4 viewProjection = projection * view;
    if (!cullingSettings_.freeze)
    {
        cameraCullingPlanes_ = frustumPlanes(viewProjection);
        for (const auto [planes, cascadeViewProjection] :
             std::views::zip(cascadeCullingPlanes_, cascades.viewProjections))
            planes = frustumPlanes(cascadeViewProjection);
    }

    const FrameData frameData{.view = view,
                              .projection = projection,
                              .inverseProjection = glm::inverse(projection),
                              .directionToLight = glm::vec4{light_.directionToLight(), 0.0f},
                              .cameraPosition = glm::vec4{camera_.worldPosition(), 0.0f},
                              .lightRadiance = glm::vec4{light_.radiance(), 0.0f},
                              .lightViewProjections = cascades.viewProjections,
                              .cascadeSplitDepths = cascades.splitDepths,
                              .cascadeTexelSizes = cascades.texelSizes,
                              .shadowMapTextureIndex = textureIndex(RendererTexture::ShadowMap),
                              .normalOffset = shadowSettings_.normalOffset,
                              .showCascades = shadowSettings_.showCascades ? 1u : 0u,
                              .environmentTextureIndex = textureIndex(RendererTexture::Environment),
                              // On the first frame there's no history, so nothing has moved.
                              .previousViewProjection = previousViewProjection_.value_or(viewProjection),
                              .cameraFrustumPlanes = cameraCullingPlanes_,
                              .cascadeFrustumPlanes = cascadeCullingPlanes_,
                              .ssaoTextureIndex = textureIndex(RendererTexture::SsaoBlur),
                              .alphaToCoverage = viewport_.multisampled() ? 1u : 0u};
    frame.shaderData.write(std::span{&frameData, 1});
    previousViewProjection_ = viewProjection;
}

void App::writeViewportDescriptors()
{
    bindlessTextures_.write(viewport_.descriptorInfo(viewport_.hdr()), textureIndex(RendererTexture::Hdr));
    // Unused at 1x, but every slot in the array has to hold a live image.
    const std::optional<MultisampledImages>& multisampled = viewport_.multisampled();
    bindlessTextures_.write(viewport_.descriptorInfo(multisampled ? multisampled->hdr : viewport_.hdr()),
                            textureIndex(RendererTexture::MultisampledHdr));
    bindlessTextures_.write(viewport_.descriptorInfo(viewport_.normal()), textureIndex(RendererTexture::Normal));
    bindlessTextures_.write(viewport_.descriptorInfo(viewport_.motion()), textureIndex(RendererTexture::Motion));
    bindlessTextures_.write(viewport_.depthDescriptorInfo(), textureIndex(RendererTexture::Depth));
    bindlessTextures_.write(viewport_.descriptorInfo(viewport_.ssao()), textureIndex(RendererTexture::Ssao));
    bindlessTextures_.write(viewport_.descriptorInfo(viewport_.ssaoBlur()), textureIndex(RendererTexture::SsaoBlur));
    bindlessTextures_.write(viewport_.tonemappedDescriptorInfo(), textureIndex(RendererTexture::Tonemapped));
}

void App::recordCommandBuffer(VkCommandBuffer cb, uint32_t imageIndex, Frame& frame, uint32_t frameIndex) const
{
    chk(vkResetCommandBuffer(cb, 0));
    VkCommandBufferBeginInfo cbBI{.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
                                  .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    chk(vkBeginCommandBuffer(cb, &cbBI));

    GpuTimer& timer = frame.gpuTimer;
    timer.reset(cb);
    const uint32_t frameScope = timer.begin(cb, "Frame");

    const uint32_t drawCommandScope = timer.begin(cb, "Draw commands");
    drawCommandPass_.record(cb, scene_, frame.shaderData.deviceAddress(), frameIndex);
    timer.end(cb, drawCommandScope);
    // The prepass and the scene pass must draw the same list, or the scene pass's EQUAL depth test fails.
    const DrawCommands cameraCommands = drawCommandPass_.cameraCommands(frameIndex);

    const uint32_t shadowScope = timer.begin(cb, "Shadows");
    shadowPass_.record(cb, scene_, drawCommandPass_.cascadeCommands(frameIndex), frame.shaderData.deviceAddress(),
                       shadowSettings_);
    timer.end(cb, shadowScope);

    const uint32_t prepassScope = timer.begin(cb, "Depth prepass");
    depthPrepass_.record(cb, viewport_, scene_, cameraCommands, frame.shaderData.deviceAddress());
    timer.end(cb, prepassScope);

    const uint32_t ssaoScope = timer.begin(cb, "SSAO");
    ssaoPass_.record(cb, viewport_,
                     {.depth = textureIndex(RendererTexture::Depth),
                      .normal = textureIndex(RendererTexture::Normal),
                      .noise = textureIndex(RendererTexture::SsaoNoise),
                      .ssao = textureIndex(RendererTexture::Ssao)},
                     frame.shaderData.deviceAddress(), ssaoSettings_);
    timer.end(cb, ssaoScope);

    const uint32_t sceneScope = timer.begin(cb, "Scene");
    scenePass_.record(cb, viewport_, scene_, cameraCommands, frame.shaderData.deviceAddress());
    timer.end(cb, sceneScope);

    if (viewport_.multisampled())
    {
        const uint32_t resolveScope = timer.begin(cb, "MSAA resolve");
        msaaResolvePass_.record(cb, viewport_, textureIndex(RendererTexture::MultisampledHdr),
                                tonemapSettings_.exposure, antiAliasingSettings_.msaaWeightedResolve);
        timer.end(cb, resolveScope);
    }

    // Debug views show raw data, so FXAA would only distort them.
    const bool useFxaa =
        antiAliasingSettings_.mode == AntiAliasingMode::Fxaa && tonemapSettings_.view == ViewportView::Lit;

    const uint32_t tonemapScope = timer.begin(cb, "Tonemap");
    tonemapPass_.record(cb, useFxaa ? viewport_.tonemapped() : viewport_.color(),
                        {.hdr = textureIndex(RendererTexture::Hdr),
                         .normal = textureIndex(RendererTexture::Normal),
                         .motion = textureIndex(RendererTexture::Motion),
                         .ssao = textureIndex(RendererTexture::SsaoBlur),
                         .ssaoRaw = textureIndex(RendererTexture::Ssao)},
                        tonemapSettings_);
    timer.end(cb, tonemapScope);

    if (useFxaa)
    {
        const uint32_t fxaaScope = timer.begin(cb, "FXAA");
        fxaaPass_.record(cb, viewport_, textureIndex(RendererTexture::Tonemapped), antiAliasingSettings_.fxaa);
        timer.end(cb, fxaaScope);
    }

    const uint32_t imguiScope = timer.begin(cb, "ImGui");
    imgui_.record(cb, swapchain_, imageIndex);
    timer.end(cb, imguiScope);

    timer.end(cb, frameScope);

    if (recorder_)
        recorder_->recordCopy(cb, swapchain_.image(imageIndex), frameIndex);

    chk(vkEndCommandBuffer(cb));
}
