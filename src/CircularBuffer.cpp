#include "CircularBuffer.h"

#include <cstdlib>
#include <iostream>

CircularBuffer::CircularBuffer(std::size_t capacity)
    : capacity_{capacity},
      buffer_(capacity_),
      head_{0},
      tail_{0},
      count_{0},
      done_{false} {
    if (capacity_ == 0) {
        std::cerr << "Error: CircularBuffer capacity must be at least 1.\n";
        std::exit(EXIT_FAILURE);
    }
}

void CircularBuffer::push(const Sample& sample) {
    std::unique_lock<std::mutex> lock{mutex_};
    while (count_ == capacity_) {
        not_full_.wait(lock);
    }

    buffer_[tail_] = sample;
    tail_ = (tail_ + 1) % capacity_;
    ++count_;

    lock.unlock();
    not_empty_.notify_one();
}

bool CircularBuffer::try_pop(Sample& out_sample) {
    std::unique_lock<std::mutex> lock{mutex_};
    while (count_ == 0 && !done_) {
        not_empty_.wait(lock);
    }

    if (count_ == 0) {
        return false;
    }

    out_sample = buffer_[head_];
    head_ = (head_ + 1) % capacity_;
    --count_;

    lock.unlock();
    not_full_.notify_one();
    return true;
}

void CircularBuffer::set_done() {
    std::lock_guard<std::mutex> lock{mutex_};
    done_ = true;
    not_empty_.notify_all();
}

std::size_t CircularBuffer::capacity() const {
    return capacity_;
}

std::size_t CircularBuffer::size() const {
    std::lock_guard<std::mutex> lock{mutex_};
    return count_;
}
