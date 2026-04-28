#include "pipeline/frame_queue.hpp"
#include "diagnostics/logger.hpp"

namespace capture {

FrameQueue::FrameQueue(size_t max_size)
    : max_size_(max_size)
{
    LOG_DEBUG("FrameQueue criada com tamanho máximo: {}", max_size_);
}

FrameQueue::~FrameQueue() {
    clear();
}

void FrameQueue::push(FramePtr frame) {
    if (!frame) {
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    
    // If the queue is full, remove the oldest frame
    if (queue_.size() >= max_size_) {
        queue_.pop();
    }
    
    queue_.push(frame);
}

FramePtr FrameQueue::pop() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (queue_.empty()) {
        return nullptr;
    }
    
    // Always return the most recent frame to minimize end-to-end latency.
    // Older queued frames are stale for live preview.
    while (queue_.size() > 1) {
        queue_.pop();
    }

    auto latest = queue_.front();
    queue_.pop();
    return latest;
}

FramePtr FrameQueue::peek() const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (queue_.empty()) {
        return nullptr;
    }
    
    return queue_.front();
}

size_t FrameQueue::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.size();
}

bool FrameQueue::empty() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.empty();
}

void FrameQueue::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    size_t count = queue_.size();
    while (!queue_.empty()) {
        queue_.pop();
    }
    
    if (count > 0) {
        LOG_DEBUG("Fila limpa, {} frames removidos", count);
    }
}

} // namespace capture
