#pragma once

#include <glm/glm.hpp>

#include "render/anti_aliasing.h"
#include "render/draw_command_pass.h"
#include "render/shadow_pass.h"
#include "render/ssao_pass.h"
#include "render/tonemap_pass.h"
#include "scene/light.h"

#include <optional>
#include <vector>

// Every setting the showcase can change.
struct ShowcaseSettings
{
    DirectionalLight light;
    ShadowSettings shadows;
    SsaoSettings ssao;
    TonemapSettings tonemap;
    AntiAliasingSettings antiAliasing;
    CullingSettings culling;
};

struct ShowcaseCameraKey
{
    float seconds{0.0f};
    glm::vec3 position{};
    glm::vec3 target{};
};

// Changes the settings from startSeconds until the end of the shot, on top of the steps before it. The overlay lists
// each label once and highlights the current one, so a toggle is just "Off" and "On" steps repeated.
struct ShowcaseStep
{
    float startSeconds{0.0f};
    const char* label{nullptr};
    void (*apply)(ShowcaseSettings& settings){nullptr};
};

struct ShowcaseShot
{
    const char* title{nullptr};
    const char* description{nullptr};
    float seconds{0.0f};
    std::vector<ShowcaseCameraKey> path;
    std::vector<ShowcaseStep> steps;
    // Changes settings continuously. Progress goes from 0 to 1 over the shot.
    void (*animate)(ShowcaseSettings& settings, float progress){nullptr};
    // The point of the viewport to magnify, from (0, 0) at the top left to (1, 1).
    std::optional<glm::vec2> magnifierCenter;
    bool titleCard{false};
    bool showDrawCounts{false};
};

struct ShowcaseFrame
{
    const ShowcaseShot& shot;
    ShowcaseSettings settings;
    glm::vec3 cameraPosition{};
    float cameraYawRadians{0.0f};
    float cameraPitchRadians{0.0f};
    const char* activeLabel{nullptr};
    float captionOpacity{0.0f};
    float blackOpacity{0.0f};
};

// The scripted tour of the renderer at a point in time, or nothing once it's over. It depends only on the time, so
// playing it live and recording it at a fixed frame rate show the same thing.
[[nodiscard]] std::optional<ShowcaseFrame> sampleShowcase(float seconds);
