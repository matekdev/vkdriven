# vkdriven

A Vulkan 1.3 renderer, built up one feature at a time.

More details, screenshots and write-ups are on the [project page](https://matek.dev/projects/vkdriven/).

## Blog

I write about building this renderer on [my blog](https://matek.dev/blog/). Some good places to start:

- [#1 - Vulkan](https://matek.dev/blog/vkdriven-1): where the series begins
- [#4 - PBR](https://matek.dev/blog/vkdriven-4): physically based rendering
- [#7 - CSM](https://matek.dev/blog/vkdriven-7): cascaded shadow maps
- [#11 - GPU Driven Rendering](https://matek.dev/blog/vkdriven-11): GPU driven rendering with frustum culling
- [#12 - SSAO](https://matek.dev/blog/vkdriven-12): screen space ambient occlusion
- [#14 - MSAA](https://matek.dev/blog/vkdriven-14): multisample anti-aliasing

New posts are also on the [RSS feed](https://matek.dev/rss.xml).

## Building

**Requirements (Windows):**
- Visual Studio 2026 with the **Desktop development with C++** workload. It includes MSVC, CMake, Ninja and vcpkg.
- [Vulkan SDK](https://vulkan.lunarg.com/sdk/home). Needed at runtime for the validation layers.

All libraries come from vcpkg and are installed on the first configure. The Vulkan core follows [How to Vulkan](https://www.howtovulkan.com/): SDL3, volk, VMA, glm and Slang, plus fastgltf and stb for loading glTF scenes, and ImGui for the debug UI.

**Visual Studio:** File → Open → Folder, pick the repo, then choose the `Debug` or `Release` preset.

**Command line** (Developer PowerShell for VS):

```
cmake --preset debug
cmake --build --preset debug
build\debug\bin\vkdriven.exe
```
