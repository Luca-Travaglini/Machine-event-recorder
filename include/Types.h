#ifndef TYPES_H
#define TYPES_H

#include <vector>

struct Sample {
    int sample_index{0};
    double value{0.0};
};

struct Config {
    double threshold{0.0};
    int pre_samples{0};
    int post_samples{0};
    int sample_ms{0};
    int write_ms{0};
};

enum class SensorType {
    vibrations,
    temperature
};

struct CaptureSample {
    int sample_index{0};
    SensorType sensor{SensorType::vibrations};
    double value{0.0};
};

struct Capture {
    int alarm_id{0};
    int trigger_index{0};
    bool has_temperature{false};
    std::vector<CaptureSample> samples{};
};

enum class EventType {
    alarm,
    ready,
    write_start,
    saved
};

#endif
