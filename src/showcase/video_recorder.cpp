#include "showcase/video_recorder.h"

#include "vk/sync.h"

#include <chrono>
#include <format>
#include <print>
#include <stdexcept>
#include <string>
#include <utility>

VideoRecorder::VideoRecorder(const Allocator& allocator, VkExtent2D extent)
    : extent_{extent}, pixels_(size_t{4} * extent.width * extent.height)
{
    for (Readback& readback : readbacks_)
        readback.buffer = Buffer{allocator, pixels_.size(), VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                 VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};

    const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    std::filesystem::create_directories("captures");
    path_ = std::filesystem::path{"captures"} / std::format("showcase_{:%Y-%m-%d_%H%M%S}.mp4", now);

    const std::string command =
        std::format("ffmpeg -loglevel error -y -f rawvideo -pixel_format bgra -video_size {}x{} -framerate {} -i - "
                    "-vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p "
                    "-c:v libx264 -preset slow -crf 17 -colorspace bt709 -color_primaries bt709 -color_trc bt709 "
                    "-color_range tv -movflags +faststart \"{}\"",
                    extent.width, extent.height, framesPerSecond, path_.string());
    ffmpeg_.reset(_popen(command.c_str(), "wb"));
    if (!ffmpeg_)
        throw std::runtime_error{"Failed to start ffmpeg"};
}

void VideoRecorder::recordCopy(VkCommandBuffer cb, VkImage image, uint32_t frameIndex) const
{
    // Wait for the UI pass to finish drawing the image before reading it.
    pipelineBarrier(cb, {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                         .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                         .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                         .dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT,
                         .dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT,
                         .oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                         .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                         .image = image,
                         .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_COLOR_BIT)});

    const VkBufferImageCopy region{
        .imageSubresource{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .layerCount = 1},
        .imageExtent{.width = extent_.width, .height = extent_.height, .depth = 1}};
    vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readbacks_[frameIndex].buffer.handle(), 1,
                           &region);

    // The submit signals its semaphore at color attachment output, so present waits for this transition too.
    pipelineBarrier(cb, {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                         .srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT,
                         .srcAccessMask = VK_ACCESS_2_NONE,
                         .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                         .dstAccessMask = VK_ACCESS_2_NONE,
                         .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                         .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                         .image = image,
                         .subresourceRange = subresourceRange(VK_IMAGE_ASPECT_COLOR_BIT)});
    // The fence alone doesn't make the copy visible to the CPU.
    pipelineBarrier(cb, VkMemoryBarrier2{.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
                                         .srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT,
                                         .srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                         .dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT,
                                         .dstAccessMask = VK_ACCESS_2_HOST_READ_BIT});
}

void VideoRecorder::frameSubmitted(uint32_t frameIndex)
{
    readbacks_[frameIndex].pending = true;
    frameCount_++;
}

void VideoRecorder::writeFrame(uint32_t frameIndex)
{
    Readback& readback = readbacks_[frameIndex];
    if (!std::exchange(readback.pending, false))
        return;

    readback.buffer.read(pixels_);
    if (std::fwrite(pixels_.data(), 1, pixels_.size(), ffmpeg_.get()) != pixels_.size())
        throw std::runtime_error{"ffmpeg stopped accepting frames. Is it installed and on the PATH?"};
}

void VideoRecorder::finish(uint32_t oldestFrameIndex)
{
    for (uint32_t i = 0; i < FrameResources::maxFramesInFlight; i++)
        writeFrame((oldestFrameIndex + i) % FrameResources::maxFramesInFlight);

    if (_pclose(ffmpeg_.release()) != 0)
        throw std::runtime_error{"ffmpeg failed to write the video"};
    std::println("Saved {} ({} frames, {:.1f} s)", path_.string(), frameCount_, seconds());
}
