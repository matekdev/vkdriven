#pragma once

#include <volk.h>

#include <glm/glm.hpp>

#include "platform/file_watcher.h"
#include "platform/window.h"
#include "profiling/benchmark.h"
#include "render/anti_aliasing.h"
#include "render/depth_prepass.h"
#include "render/draw_command_pass.h"
#include "render/fxaa_pass.h"
#include "render/msaa_resolve_pass.h"
#include "render/scene_pass.h"
#include "render/shadow_pass.h"
#include "render/ssao_pass.h"
#include "render/tonemap_pass.h"
#include "scene/camera.h"
#include "scene/light.h"
#include "scene/scene.h"
#include "showcase/showcase.h"
#include "showcase/video_recorder.h"
#include "ui/imgui_layer.h"
#include "ui/viewport_target.h"
#include "vk/allocator.h"
#include "vk/bindless_textures.h"
#include "vk/command_pool.h"
#include "vk/device.h"
#include "vk/frame_resources.h"
#include "vk/instance.h"
#include "vk/pipeline_cache.h"
#include "vk/shader_compiler.h"
#include "vk/surface.h"
#include "vk/swapchain.h"
#include "vk/texture.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

enum class RunMode
{
    Interactive,
    // Runs the benchmark once the viewport has settled, then quits. Vsync is off, so the GPU never idles
    // waiting on the display and its clocks stay up.
    Benchmark,
    // Plays the scripted tour of the renderer's features full-window, then quits.
    Showcase,
    // Renders the showcase to a video at a fixed frame rate, then quits.
    Record,
};

// Owns the whole renderer. Members are declared in dependency order, so they're created top to
// bottom and destroyed bottom to top; the destructor only has to wait for the GPU first.
// Throws std::runtime_error from the constructor if an asset or shader fails to load.
class App
{
  public:
    explicit App(RunMode mode);
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;
    App(App&&) = delete;
    App& operator=(App&&) = delete;

    void run();

  private:
    [[nodiscard]] bool handleEvents();
    // Switches the viewport images and the scene's pipelines to the sample count the settings ask for.
    void applySampleCount();
    [[nodiscard]] bool showcasing() const
    {
        return mode_ == RunMode::Showcase || mode_ == RunMode::Record;
    }
    // Moves the showcase to its next frame. Returns false once it's over.
    [[nodiscard]] bool advanceShowcase();
    void drawUi();
    void drawFrame();
    void updateFrameData(Frame& frame);
    void recordCommandBuffer(VkCommandBuffer cb, uint32_t imageIndex, Frame& frame, uint32_t frameIndex) const;

    enum class RendererTexture : uint32_t
    {
        Hdr,
        MultisampledHdr,
        ShadowMap,
        Environment,
        Normal,
        Motion,
        Depth,
        Ssao,
        SsaoBlur,
        SsaoNoise,
        Tonemapped,
        Count
    };

    [[nodiscard]] uint32_t textureIndex(RendererTexture slot) const
    {
        return static_cast<uint32_t>(scene_.textures().size()) + static_cast<uint32_t>(slot);
    }

    // The viewport images are recreated when the size or sample count changes, so their descriptors are
    // rewritten then too.
    void writeViewportDescriptors();

    RunMode mode_;
    Window window_;
    Instance instance_;
    Surface surface_;
    Device device_;
    Allocator allocator_;
    Swapchain swapchain_;
    CommandPool commandPool_;
    FrameResources frames_;
    Scene scene_;
    Texture environment_;
    BindlessTextures bindlessTextures_;
    ShaderCompiler shaderCompiler_;
    PipelineCache pipelineCache_;
    std::filesystem::path shaderDirectory_;
    DrawCommandPass drawCommandPass_;
    ShadowPass shadowPass_;
    DepthPrepass depthPrepass_;
    SsaoPass ssaoPass_;
    ScenePass scenePass_;
    MsaaResolvePass msaaResolvePass_;
    TonemapPass tonemapPass_;
    FxaaPass fxaaPass_;
    FileWatcher shaderWatcher_;
    ImGuiLayer imgui_;
    ViewportTarget viewport_;

    Camera camera_{glm::vec3{-8.0f, 2.0f, 0.0f}, glm::radians(90.0f), 0.0f};
    DirectionalLight light_;
    ShadowSettings shadowSettings_;
    SsaoSettings ssaoSettings_;
    TonemapSettings tonemapSettings_;
    AntiAliasingSettings antiAliasingSettings_;
    CullingSettings cullingSettings_;
    std::array<glm::vec4, 6> cameraCullingPlanes_{};
    std::array<std::array<glm::vec4, 6>, ShadowPass::cascadeCount> cascadeCullingPlanes_{};
    VisibleDrawCounts visibleDrawCounts_;
    std::vector<GpuTiming> gpuTimings_;
    float cpuRecordMilliseconds_{0.0f};
    Benchmark benchmark_;
    std::optional<ShowcaseFrame> showcaseFrame_;
    float showcaseSeconds_{0.0f};
    std::optional<VideoRecorder> recorder_;
    glm::vec2 mouseDelta_{};
    std::optional<glm::mat4> previousViewProjection_;
    bool viewportHovered_{false};

    VkExtent2D requestedViewportExtent_{};
    bool updateSwapchain_{false};
    bool reloadRequested_{false};
};
