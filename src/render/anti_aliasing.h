#pragma once

#include <volk.h>

#include "render/fxaa_pass.h"

enum class AntiAliasingMode
{
    None,
    Fxaa,
    Msaa,
};

struct AntiAliasingSettings
{
    AntiAliasingMode mode{AntiAliasingMode::Fxaa};
    FxaaSettings fxaa;
    // Vulkan guarantees 4x, the other counts depend on the GPU.
    VkSampleCountFlagBits msaaSampleCount{VK_SAMPLE_COUNT_4_BIT};
    // Keeps very bright samples from taking over the pixels they only partly cover.
    bool msaaWeightedResolve{true};

    // The count the scene should render with in the current mode.
    [[nodiscard]] VkSampleCountFlagBits sampleCount() const
    {
        return mode == AntiAliasingMode::Msaa ? msaaSampleCount : VK_SAMPLE_COUNT_1_BIT;
    }
};
