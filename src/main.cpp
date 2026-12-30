#include <SDL3/SDL_main.h>

#include "app.h"

#include <algorithm>
#include <exception>
#include <print>
#include <span>
#include <string_view>

namespace
{

RunMode parseRunMode(std::span<char*> arguments)
{
    const auto has = [&](std::string_view flag) { return std::ranges::contains(arguments, flag); };
    if (has("--benchmark"))
        return RunMode::Benchmark;
    if (has("--record"))
        return RunMode::Record;
    if (has("--showcase"))
        return RunMode::Showcase;
    return RunMode::Interactive;
}

} // namespace

int main(int argc, char** argv)
{
    const std::span arguments{argv, static_cast<size_t>(argc)};

    try
    {
        App app{parseRunMode(arguments.subspan(1))};
        app.run();
    }
    catch (const std::exception& e)
    {
        std::println(stderr, "{}", e.what());
        return 1;
    }
    return 0;
}
