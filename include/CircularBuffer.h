#ifndef CIRCULAR_BUFFER_H
#define CIRCULAR_BUFFER_H

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <vector>

#include "Types.h"

class CircularBuffer {
public:
    explicit CircularBuffer(std::size_t capacity);

    CircularBuffer(const CircularBuffer&) = delete;
    CircularBuffer& operator=(const CircularBuffer&) = delete;

    void push(const Sample& sample);
    bool try_pop(Sample& out_sample);
    void set_done();

    std::size_t capacity() const;
    std::size_t size() const;

private:
    std::size_t capacity_;
    std::vector<Sample> buffer_;
    std::size_t head_;
    std::size_t tail_;
    std::size_t count_;
    bool done_;
    mutable std::mutex mutex_;
    std::condition_variable not_full_;
    std::condition_variable not_empty_;
};

#endif
