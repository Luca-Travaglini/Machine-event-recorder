#include "Detector.h"

#include <iostream>

Detector::Detector(const Config& config, CircularBuffer& buffer)
    : config_{config},
      buffer_{buffer},
      armed_{true},
      next_alarm_id_{1},
      samples_processed_{0} {}

void Detector::operator()() {
    Sample sample{};
    while (buffer_.try_pop(sample)) {
        ++samples_processed_;
        if (check_rising_edge(sample.value)) {
            const int alarm_id{next_alarm_id_};
            ++next_alarm_id_;
            std::cout << "Alarm " << alarm_id
                      << " triggered at sample_index=" << sample.sample_index
                      << " (value=" << sample.value << ")\n";
        }
    }

    const int total_alarms{next_alarm_id_ - 1};
    std::cout << "Detector finished: processed " << samples_processed_
              << " samples, detected " << total_alarms << " alarms.\n";
}

bool Detector::check_rising_edge(double value) {
    if (armed_ && value >= config_.threshold) {
        armed_ = false;
        return true;
    }

    if (!armed_ && value < config_.threshold) {
        armed_ = true;
    }

    return false;
}
