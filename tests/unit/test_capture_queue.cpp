#include <chrono>
#include <cmath>
#include <cstddef>
#include <thread>
#include <vector>

#include "CaptureQueue.h"
#include "Types.h"
#include "test_support.h"

class CaptureProducer {
public:
    CaptureProducer(CaptureQueue& queue, int total_captures, int delay_ms)
        : queue_{queue},
          total_captures_{total_captures},
          delay_ms_{delay_ms} {}

    void operator()() {
        for (int i{1}; i <= total_captures_; ++i) {
            if (delay_ms_ > 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds{delay_ms_});
            }
            Capture capture{};
            capture.alarm_id = i;
            capture.trigger_index = i * 10;
            capture.samples.push_back(Sample{i * 10, static_cast<double>(i) * 2.5});
            queue_.push(capture);
        }
        queue_.set_done();
    }

private:
    CaptureQueue& queue_;
    int total_captures_;
    int delay_ms_;
};

class CaptureConsumer {
public:
    CaptureConsumer(CaptureQueue& queue, std::vector<Capture>& received, int delay_ms)
        : queue_{queue},
          received_{received},
          delay_ms_{delay_ms} {}

    void operator()() {
        Capture capture{};
        while (queue_.try_pop(capture)) {
            received_.push_back(capture);
            if (delay_ms_ > 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds{delay_ms_});
            }
        }
    }

private:
    CaptureQueue& queue_;
    std::vector<Capture>& received_;
    int delay_ms_;
};

static bool approx_equal(double a, double b) {
    return std::fabs(a - b) < 1e-9;
}

static void test_fifo_order(int& failures) {
    CaptureQueue queue{};
    check(queue.size() == 0, "new CaptureQueue starts empty", failures);

    Capture c1{1, 3, {Sample{2, 4.0}, Sample{3, 5.0}}};
    Capture c2{2, 6, {Sample{5, 2.0}, Sample{6, 6.0}}};
    queue.push(c1);
    queue.push(c2);
    check(queue.size() == 2, "queue size is 2 after two pushes", failures);

    Capture out{};
    check(queue.try_pop(out) && out.alarm_id == 1 && out.trigger_index == 3 &&
              out.samples.size() == 2 && approx_equal(out.samples[1].value, 5.0),
          "first try_pop returns capture 1 in FIFO order", failures);
    check(queue.try_pop(out) && out.alarm_id == 2 && out.trigger_index == 6 &&
              out.samples.size() == 2 && approx_equal(out.samples[1].value, 6.0),
          "second try_pop returns capture 2 in FIFO order", failures);
    check(queue.size() == 0, "queue is empty after popping both captures", failures);
}

static void test_empty_set_done(int& failures) {
    CaptureQueue queue{};
    queue.set_done();

    Capture out{};
    check(!queue.try_pop(out), "try_pop returns false immediately on empty done queue", failures);
}

static void test_threaded_drain(int& failures) {
    const int total{20};
    CaptureQueue queue{};
    std::vector<Capture> received{};

    std::thread producer{CaptureProducer{queue, total, 0}};
    std::thread consumer{CaptureConsumer{queue, received, 2}};

    producer.join();
    consumer.join();

    bool ok{received.size() == static_cast<std::size_t>(total)};
    for (int i{0}; ok && i < total; ++i) {
        const Capture& c{received[static_cast<std::size_t>(i)]};
        const int expected_id{i + 1};
        if (c.alarm_id != expected_id || c.trigger_index != expected_id * 10 ||
            c.samples.size() != 1 ||
            !approx_equal(c.samples[0].value, static_cast<double>(expected_id) * 2.5)) {
            ok = false;
        }
    }
    check(ok, "slow consumer drains all 20 captures in FIFO order after set_done()", failures);
    check(queue.size() == 0, "queue is empty after threaded drain", failures);
}

static void test_wake_blocked_consumer(int& failures) {
    CaptureQueue queue{};
    std::vector<Capture> received{};

    std::thread consumer{CaptureConsumer{queue, received, 0}};
    std::this_thread::sleep_for(std::chrono::milliseconds{20});
    queue.set_done();
    consumer.join();

    check(received.empty(), "blocked consumer wakes on set_done() and exits with 0 captures",
          failures);
}

int main() {
    int failures{0};

    test_fifo_order(failures);
    test_empty_set_done(failures);
    test_threaded_drain(failures);
    test_wake_blocked_consumer(failures);

    return summarize_tests("CaptureQueueTests", failures);
}
