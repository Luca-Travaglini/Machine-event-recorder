#include <chrono>
#include <cmath>
#include <cstddef>
#include <thread>
#include <vector>

#include "CircularBuffer.h"
#include "Types.h"
#include "test_support.h"

namespace {

bool approx_equal(double a, double b) {
    return std::fabs(a - b) < 1e-9;
}

class ProducerWorker {
public:
    ProducerWorker(CircularBuffer& buffer, int total_samples, int delay_ms)
        : buffer_{buffer},
          total_samples_{total_samples},
          delay_ms_{delay_ms} {}

    void operator()() {
        for (int i{0}; i < total_samples_; ++i) {
            if (delay_ms_ > 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds{delay_ms_});
            }
            Sample sample{i, static_cast<double>(i) * 1.5};
            buffer_.push(sample);
        }
        buffer_.set_done();
    }

private:
    CircularBuffer& buffer_;
    int total_samples_;
    int delay_ms_;
};

class ConsumerWorker {
public:
    ConsumerWorker(CircularBuffer& buffer, std::vector<Sample>& received, int delay_ms)
        : buffer_{buffer},
          received_{received},
          delay_ms_{delay_ms} {}

    void operator()() {
        Sample sample{};
        while (buffer_.try_pop(sample)) {
            received_.push_back(sample);
            if (delay_ms_ > 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds{delay_ms_});
            }
        }
    }

private:
    CircularBuffer& buffer_;
    std::vector<Sample>& received_;
    int delay_ms_;
};

void test_fifo_and_wrap_around(int& failures) {
    CircularBuffer buffer{3};
    check(buffer.capacity() == 3, "capacity() reports configured capacity", failures);
    check(buffer.size() == 0, "new buffer starts empty", failures);

    buffer.push(Sample{0, 1.0});
    buffer.push(Sample{1, 2.0});
    buffer.push(Sample{2, 3.0});
    check(buffer.size() == 3, "buffer reaches full capacity after 3 pushes", failures);

    Sample out{};
    check(buffer.try_pop(out) && out.sample_index == 0 && approx_equal(out.value, 1.0),
          "first pop returns sample 0", failures);
    check(buffer.try_pop(out) && out.sample_index == 1 && approx_equal(out.value, 2.0),
          "second pop returns sample 1", failures);
    check(buffer.size() == 1, "buffer size is 1 after popping 2 of 3", failures);

    buffer.push(Sample{3, 4.0});
    buffer.push(Sample{4, 5.0});
    check(buffer.size() == 3, "tail wraps around and refills buffer to capacity 3", failures);

    check(buffer.try_pop(out) && out.sample_index == 2 && approx_equal(out.value, 3.0),
          "third pop returns sample 2 before head wraps", failures);
    check(buffer.try_pop(out) && out.sample_index == 3 && approx_equal(out.value, 4.0),
          "fourth pop returns sample 3 after head wraps", failures);
    check(buffer.try_pop(out) && out.sample_index == 4 && approx_equal(out.value, 5.0),
          "fifth pop returns sample 4 after wrap-around", failures);
    check(buffer.size() == 0, "buffer is empty after draining wrapped items", failures);
}

void test_empty_set_done(int& failures) {
    CircularBuffer buffer{2};
    buffer.set_done();

    Sample out{99, 99.0};
    check(!buffer.try_pop(out), "try_pop returns false immediately on empty done buffer", failures);
}

void test_blocking_and_drain(int& failures) {
    {
        const int total{40};
        CircularBuffer buffer{3};
        std::vector<Sample> received{};
        received.reserve(static_cast<std::size_t>(total));

        std::thread producer{ProducerWorker{buffer, total, 0}};
        std::thread consumer{ConsumerWorker{buffer, received, 2}};

        producer.join();
        consumer.join();

        bool order_ok{received.size() == static_cast<std::size_t>(total)};
        for (int i{0}; order_ok && i < total; ++i) {
            const Sample& s{received[static_cast<std::size_t>(i)]};
            if (s.sample_index != i || !approx_equal(s.value, static_cast<double>(i) * 1.5)) {
                order_ok = false;
            }
        }
        check(order_ok, "slow consumer drains all 40 samples in FIFO order with producer blocking",
              failures);
        check(buffer.size() == 0, "buffer is empty after slow consumer drain", failures);
    }

    {
        const int total{25};
        CircularBuffer buffer{3};
        std::vector<Sample> received{};
        received.reserve(static_cast<std::size_t>(total));

        std::thread producer{ProducerWorker{buffer, total, 2}};
        std::thread consumer{ConsumerWorker{buffer, received, 0}};

        producer.join();
        consumer.join();

        bool order_ok{received.size() == static_cast<std::size_t>(total)};
        for (int i{0}; order_ok && i < total; ++i) {
            const Sample& s{received[static_cast<std::size_t>(i)]};
            if (s.sample_index != i || !approx_equal(s.value, static_cast<double>(i) * 1.5)) {
                order_ok = false;
            }
        }
        check(order_ok, "fast consumer receives all 25 samples in FIFO order while waiting on empty",
              failures);
        check(buffer.size() == 0, "buffer is empty after fast consumer drain", failures);
    }
}

void test_wake_blocked_consumer_on_done(int& failures) {
    CircularBuffer buffer{2};
    std::vector<Sample> received{};

    std::thread consumer{ConsumerWorker{buffer, received, 0}};
    std::this_thread::sleep_for(std::chrono::milliseconds{20});
    buffer.set_done();
    consumer.join();

    check(received.empty(), "blocked consumer wakes on set_done() and exits with 0 samples",
          failures);
}

}  // namespace

int main() {
    int failures{0};

    test_fifo_and_wrap_around(failures);
    test_empty_set_done(failures);
    test_blocking_and_drain(failures);
    test_wake_blocked_consumer_on_done(failures);

    return summarize_tests("CircularBufferTests", failures);
}
