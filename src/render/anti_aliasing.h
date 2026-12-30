#pragma once

#include "render/fxaa_pass.h"

enum class AntiAliasingMode
{
    None,
    Fxaa,
};

struct AntiAliasingSettings
{
    AntiAliasingMode mode{AntiAliasingMode::Fxaa};
    FxaaSettings fxaa;
};
