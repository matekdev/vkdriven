#pragma once

#include <volk.h>

#include "vk/image.h"
#include "vk/sync.h"

// Points the attachment at the multisampled image, and resolves that into the attachment's original image when the
// pass ends. The samples themselves are thrown away; set storeOp afterwards if a later pass needs them.
inline void renderMultisampled(VkRenderingAttachmentInfo& attachment, const Image& multisampled,
                               VkResolveModeFlagBits resolveMode)
{
    attachment.resolveMode = resolveMode;
    attachment.resolveImageView = attachment.imageView;
    attachment.resolveImageLayout = attachment.imageLayout;
    attachment.imageView = multisampled.view();
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
}

// Readies a multisampled color image for a pass that clears it. Only the same pass in the previous frame touches
// it, and no shader reads it, so the only thing to wait for is that pass's attachment writes.
inline VkImageMemoryBarrier2 multisampledColorBarrier(const Image& image)
{
    return {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
            .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .newLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
            .image = image.handle(),
            .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_COLOR_BIT)};
}
