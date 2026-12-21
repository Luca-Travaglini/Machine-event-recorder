#include "CaptureQueue.h"

CaptureQueue::CaptureQueue()
    : queue_{},
      done_{false} {}

void CaptureQueue::push(const Capture& capture) {
    std::unique_lock<std::mutex> lock{mutex_};
    queue_.push(capture);
    lock.unlock();
    not_empty_.notify_one();
}

bool CaptureQueue::try_pop(Capture& out_capture) {
    std::unique_lock<std::mutex> lock{mutex_};
    while (queue_.empty() && !done_) {
        not_empty_.wait(lock);
    }

    if (queue_.empty()) {
        return false;
    }

    out_capture = queue_.front();
    queue_.pop();
    lock.unlock();
    return true;
}

void CaptureQueue::set_done() {
    std::lock_guard<std::mutex> lock{mutex_};
    done_ = true;
    not_empty_.notify_all();
}

std::size_t CaptureQueue::size() const {
    std::lock_guard<std::mutex> lock{mutex_};
    return queue_.size();
}
