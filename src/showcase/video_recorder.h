#pragma once

#include <volk.h>

#include "vk/buffer.h"
#include "vk/frame_resources.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <vector>

class Allocator;

// Copies presented images back to the CPU and pipes them to ffmpeg, which has to be on the PATH. The video plays at
// framesPerSecond however long each frame took to render.
class VideoRecorder
{
  public:
    static constexpr uint32_t framesPerSecond = 60;

    // Images must be B8G8R8A8 and stay this size for the whole recording.
    VideoRecorder(const Allocator& allocator, VkExtent2D extent);

    // Copies an image that's ready to present, and leaves it ready to present.
    void recordCopy(VkCommandBuffer cb, VkImage image, uint32_t frameIndex) const;
    // Call after submitting the commands from recordCopy().
    void frameSubmitted(uint32_t frameIndex);
    // Sends the frame's last copy to ffmpeg, if there is one. Its fence must have been waited on.
    // Throws std::runtime_error if ffmpeg isn't running.
    void writeFrame(uint32_t frameIndex);
    // Writes the frames still in flight, oldest first, and closes the video. The GPU must be idle.
    // Throws std::runtime_error if ffmpeg failed.
    void finish(uint32_t oldestFrameIndex);

    [[nodiscard]] float seconds() const
    {
        return static_cast<float>(frameCount_) / static_cast<float>(framesPerSecond);
    }

    [[nodiscard]] VkExtent2D extent() const
    {
        return extent_;
    }

  private:
    struct Readback
    {
        Buffer buffer;
        bool pending{false};
    };

    struct PipeCloser
    {
        void operator()(FILE* pipe) const
        {
            _pclose(pipe);
        }
    };

    VkExtent2D extent_;
    std::filesystem::path path_;
    std::array<Readback, FrameResources::maxFramesInFlight> readbacks_;
    std::vector<std::byte> pixels_;
    std::unique_ptr<FILE, PipeCloser> ffmpeg_;
    uint32_t frameCount_{0};
};
