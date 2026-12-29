#pragma once

#include <volk.h>

#include <imgui.h>

#include "vk/handle.h"
#include "vk/image.h"

class Allocator;

// Offscreen viewport images. The color image is shown in the ImGui "Viewport" window.
// The color image is registered with the ImGui Vulkan backend, so this must be destroyed before it.
class ViewportTarget
{
  public:
    // The scene renders through the sRGB format so its linear output gets encoded. ImGui samples the
    // same bytes through the UNORM format so they reach the UNORM swapchain without being decoded.
    static constexpr VkFormat colorFormat = VK_FORMAT_R8G8B8A8_SRGB;
    static constexpr VkFormat displayFormat = VK_FORMAT_R8G8B8A8_UNORM;
    static constexpr VkFormat hdrFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
    static constexpr VkFormat normalFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
    static constexpr VkFormat motionFormat = VK_FORMAT_R16G16_SFLOAT;
    static constexpr VkFormat ssaoFormat = VK_FORMAT_R8_UNORM;

    ViewportTarget(const Allocator& allocator, VkFormat depthFormat, VkExtent2D extent);
    ~ViewportTarget();

    ViewportTarget(const ViewportTarget&) = delete;
    ViewportTarget& operator=(const ViewportTarget&) = delete;
    ViewportTarget(ViewportTarget&&) = delete;
    ViewportTarget& operator=(ViewportTarget&&) = delete;

    // True if the extent is non-zero and differs from the current size.
    [[nodiscard]] bool needsResize(VkExtent2D extent) const;

    // Recreates every image at the new size. The GPU must not be using the old ones.
    void resize(VkExtent2D extent);

    [[nodiscard]] VkExtent2D extent() const
    {
        return extent_;
    }

    [[nodiscard]] const Image& color() const
    {
        return color_;
    }

    // The color image through displayFormat, for passes that write already sRGB-encoded colors.
    [[nodiscard]] VkImageView displayView() const
    {
        return displayView_.get();
    }

    // Where the tonemap pass writes when FXAA runs after it.
    [[nodiscard]] const Image& tonemapped() const
    {
        return tonemapped_;
    }

    [[nodiscard]] const Image& depth() const
    {
        return depth_;
    }

    [[nodiscard]] const Image& hdr() const
    {
        return hdr_;
    }

    [[nodiscard]] const Image& normal() const
    {
        return normal_;
    }

    [[nodiscard]] const Image& motion() const
    {
        return motion_;
    }

    [[nodiscard]] const Image& ssao() const
    {
        return ssao_;
    }

    [[nodiscard]] const Image& ssaoBlur() const
    {
        return ssaoBlur_;
    }

    [[nodiscard]] VkDescriptorImageInfo descriptorInfo(const Image& image) const
    {
        return {.sampler = sampler_.get(),
                .imageView = image.view(),
                .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    }

    [[nodiscard]] VkDescriptorImageInfo depthDescriptorInfo() const
    {
        return {.sampler = nearestSampler_.get(),
                .imageView = depth_.view(),
                .imageLayout = VK_IMAGE_LAYOUT_READ_ONLY_OPTIMAL};
    }

    // Samples the tonemapped image through displayFormat, so its colors stay sRGB-encoded.
    [[nodiscard]] VkDescriptorImageInfo tonemappedDescriptorInfo() const
    {
        return {.sampler = sampler_.get(),
                .imageView = tonemappedDisplayView_.get(),
                .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    }

    [[nodiscard]] ImTextureID texture() const;

  private:
    void create(VkExtent2D extent);
    void destroy();

    const Allocator& allocator_;
    VkFormat depthFormat_;
    VkExtent2D extent_{};
    Image color_;
    Image tonemapped_;
    Image depth_;
    Image hdr_;
    Image normal_;
    Image motion_;
    Image ssao_;
    Image ssaoBlur_;
    DeviceHandle<VkSampler> sampler_;
    DeviceHandle<VkSampler> nearestSampler_;
    DeviceHandle<VkImageView> displayView_;
    DeviceHandle<VkImageView> tonemappedDisplayView_;
    VkDescriptorSet texture_{VK_NULL_HANDLE};
};
