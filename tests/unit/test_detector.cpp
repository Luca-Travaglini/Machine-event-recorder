#include <chrono>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

#include "CaptureQueue.h"
#include "CircularBuffer.h"
#include "Detector.h"
#include "EventLogger.h"
#include "Types.h"
#include "test_support.h"

static bool approx_equal(double a, double b) {
    return std::fabs(a - b) < 1e-9;
}

static bool capture_matches(const Capture& capture,
                            int expected_id,
                            int expected_trigger,
                            const std::vector<int>& expected_indices,
                            const std::vector<double>& expected_values) {
    if (capture.alarm_id != expected_id || capture.trigger_index != expected_trigger) {
        return false;
    }
    if (capture.samples.size() != expected_indices.size() ||
        capture.samples.size() != expected_values.size()) {
        return false;
    }
    for (std::size_t i{0}; i < capture.samples.size(); ++i) {
        if (capture.samples[i].sample_index != expected_indices[i] ||
            !approx_equal(capture.samples[i].value, expected_values[i])) {
            return false;
        }
    }
    return true;
}

static void run_detector_case(const Config& config,
                              const std::vector<double>& values,
                              std::vector<Capture>& out_captures,
                              std::vector<std::string>& out_log_lines) {
    out_captures.clear();
    out_log_lines.clear();

    const std::filesystem::path log_path{"/tmp/test_detector_events.csv"};
    std::error_code ec{};
    std::filesystem::remove(log_path, ec);

    CircularBuffer buffer{values.size() + 1};
    for (std::size_t i{0}; i < values.size(); ++i) {
        buffer.push(Sample{static_cast<int>(i), values[i]});
    }
    buffer.set_done();

    CaptureQueue capture_queue{};
    const auto start_time = std::chrono::steady_clock::now();
    {
        EventLogger logger{log_path.string(), start_time};
        Detector detector{config, buffer, capture_queue, logger};
        detector();
    }

    Capture capture{};
    while (capture_queue.try_pop(capture)) {
        out_captures.push_back(capture);
    }

    std::ifstream in{log_path};
    std::string line{};
    while (std::getline(in, line)) {
        out_log_lines.push_back(line);
    }

    std::filesystem::remove(log_path, ec);
}

static void test_normal_capture(int& failures) {
    const Config cfg{5.0, 2, 3, 10, 0};
    const std::vector<double> signal{1.0, 2.0, 4.0, 5.0, 7.0, 2.0, 1.0, 1.0};
    std::vector<Capture> captures{};
    std::vector<std::string> log_lines{};

    run_detector_case(cfg, signal, captures, log_lines);

    check(captures.size() == 1, "normal capture produces 1 capture", failures);
    if (captures.size() == 1) {
        check(capture_matches(captures[0], 1, 3, {1, 2, 3, 4, 5, 6},
                              {2.0, 4.0, 5.0, 7.0, 2.0, 1.0}),
              "normal capture collects [k-P, k+Q] = [1, 6]", failures);
    }
    check(log_lines.size() == 3 &&
              log_lines[0] == "event,alarm_id,trigger_index,elapsed_ms" &&
              log_lines[1].find("alarm,1,3,") == 0 &&
              log_lines[2].find("ready,1,3,") == 0,
          "normal capture logs header, alarm, and ready in order", failures);
}

static void test_trigger_at_index_zero(int& failures) {
    const Config cfg{5.0, 2, 3, 10, 0};
    const std::vector<double> signal{5.0, 6.0, 1.0, 1.0, 2.0};
    std::vector<Capture> captures{};
    std::vector<std::string> log_lines{};

    run_detector_case(cfg, signal, captures, log_lines);

    check(captures.size() == 1, "trigger at index 0 produces 1 capture", failures);
    if (captures.size() == 1) {
        check(capture_matches(captures[0], 1, 0, {0, 1, 2, 3}, {5.0, 6.0, 1.0, 1.0}),
              "trigger at index 0 truncates start window to [0, 3]", failures);
    }
}

static void test_overlapping_alarms(int& failures) {
    const Config cfg{5.0, 2, 3, 10, 0};
    const std::vector<double> signal{1.0, 2.0, 4.0, 5.0, 7.0, 2.0, 6.0, 4.0, 1.0, 2.0, 1.0};
    std::vector<Capture> captures{};
    std::vector<std::string> log_lines{};

    run_detector_case(cfg, signal, captures, log_lines);

    check(captures.size() == 2, "overlapping Scenario A signal produces 2 captures", failures);
    if (captures.size() == 2) {
        check(capture_matches(captures[0], 1, 3, {1, 2, 3, 4, 5, 6},
                              {2.0, 4.0, 5.0, 7.0, 2.0, 6.0}),
              "overlapping capture 1 matches [1, 6]", failures);
        check(capture_matches(captures[1], 2, 6, {4, 5, 6, 7, 8, 9},
                              {7.0, 2.0, 6.0, 4.0, 1.0, 2.0}),
              "overlapping capture 2 matches [4, 9] sharing samples 4, 5, 6", failures);
    }

    const Config wide_cfg{5.0, 1, 4, 10, 0};
    const std::vector<double> multi_signal{0.0, 6.0, 1.0, 6.0, 1.0, 6.0, 1.0, 1.0, 1.0, 1.0};
    run_detector_case(wide_cfg, multi_signal, captures, log_lines);

    check(captures.size() == 3, "three simultaneously open captures all emit", failures);
    if (captures.size() == 3) {
        check(capture_matches(captures[0], 1, 1, {0, 1, 2, 3, 4, 5},
                              {0.0, 6.0, 1.0, 6.0, 1.0, 6.0}),
              "triple overlap capture 1 matches [0, 5]", failures);
        check(capture_matches(captures[1], 2, 3, {2, 3, 4, 5, 6, 7},
                              {1.0, 6.0, 1.0, 6.0, 1.0, 1.0}),
              "triple overlap capture 2 matches [2, 7]", failures);
        check(capture_matches(captures[2], 3, 5, {4, 5, 6, 7, 8, 9},
                              {1.0, 6.0, 1.0, 1.0, 1.0, 1.0}),
              "triple overlap capture 3 matches [4, 9]", failures);
    }
}

static void test_zero_post_samples(int& failures) {
    const Config cfg{5.0, 2, 0, 10, 0};
    const std::vector<double> signal{1.0, 2.0, 3.0, 5.0, 7.0, 1.0, 6.0};
    std::vector<Capture> captures{};
    std::vector<std::string> log_lines{};

    run_detector_case(cfg, signal, captures, log_lines);

    check(captures.size() == 2, "post_samples == 0 completes both alarms immediately", failures);
    if (captures.size() == 2) {
        check(capture_matches(captures[0], 1, 3, {1, 2, 3}, {2.0, 3.0, 5.0}),
              "post_samples == 0 capture 1 matches [1, 3]", failures);
        check(capture_matches(captures[1], 2, 6, {4, 5, 6}, {7.0, 1.0, 6.0}),
              "post_samples == 0 capture 2 matches [4, 6]", failures);
    }
}

static void test_end_of_stream_truncation(int& failures) {
    const Config cfg{5.0, 2, 3, 10, 0};
    const std::vector<double> signal{5.0, 6.0, 1.0, 1.0, 7.0};
    std::vector<Capture> captures{};
    std::vector<std::string> log_lines{};

    run_detector_case(cfg, signal, captures, log_lines);

    check(captures.size() == 2, "Scenario B signal produces 2 captures", failures);
    if (captures.size() == 2) {
        check(capture_matches(captures[0], 1, 0, {0, 1, 2, 3}, {5.0, 6.0, 1.0, 1.0}),
              "Scenario B capture 1 matches [0, 3]", failures);
        check(capture_matches(captures[1], 2, 4, {2, 3, 4}, {1.0, 1.0, 7.0}),
              "Scenario B capture 2 flushes truncated [2, 4] at end of stream", failures);
    }
}

static void test_no_alarms(int& failures) {
    const Config cfg{5.0, 2, 3, 10, 0};
    const std::vector<double> signal{1.0, 2.0, 4.9, 3.5, 0.0};
    std::vector<Capture> captures{};
    std::vector<std::string> log_lines{};

    run_detector_case(cfg, signal, captures, log_lines);

    check(captures.empty(), "no-alarm signal produces 0 captures", failures);
    check(log_lines.size() == 1 && log_lines[0] == "event,alarm_id,trigger_index,elapsed_ms",
          "no-alarm signal writes header-only events.csv", failures);
}

int main() {
    int failures{0};

    test_normal_capture(failures);
    test_trigger_at_index_zero(failures);
    test_overlapping_alarms(failures);
    test_zero_post_samples(failures);
    test_end_of_stream_truncation(failures);
    test_no_alarms(failures);

    return summarize_tests("DetectorTests", failures);
}
