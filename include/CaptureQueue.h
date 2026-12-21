#ifndef CAPTURE_QUEUE_H
#define CAPTURE_QUEUE_H

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <queue>

#include "Types.h"

class CaptureQueue {
public:
    CaptureQueue();

    CaptureQueue(const CaptureQueue&) = delete;
    CaptureQueue& operator=(const CaptureQueue&) = delete;

    void push(const Capture& capture);
    bool try_pop(Capture& out_capture);
    void set_done();

    std::size_t size() const;

private:
    std::queue<Capture> queue_;
    bool done_;
    mutable std::mutex mutex_;
    std::condition_variable not_empty_;
};

#endif
