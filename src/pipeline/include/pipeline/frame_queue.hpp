#pragma once

#include "pipeline/frame.hpp"
#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>

namespace capture {

/**
 * @brief Thread-safe queue for video frames
 * 
 * Uses a producer-consumer pattern with a size limit to avoid
 * excessive memory usage.
 */
class FrameQueue {
public:
    explicit FrameQueue(size_t max_size = 3);
    ~FrameQueue();

    // Adds a frame to the queue (drops the oldest if full)
    void push(FramePtr frame);

    // Removes and returns the next frame (returns nullptr if empty)
    FramePtr pop();

    // Returns the next frame without removing it (returns nullptr if empty)
    FramePtr peek() const;

    // Returns the current queue size
    [[nodiscard]] size_t size() const;

    // Checks whether the queue is empty
    [[nodiscard]] bool empty() const;

    // Clears all frames from the queue
    void clear();

    // Gets the maximum queue size
    [[nodiscard]] size_t max_size() const { return max_size_; }

private:
    mutable std::mutex mutex_;
    std::queue<FramePtr> queue_;
    size_t max_size_;
};

} // namespace capture
