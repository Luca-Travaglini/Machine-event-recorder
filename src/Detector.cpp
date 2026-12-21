#include "Detector.h"

#include <cstddef>

Detector::Detector(const Config& config,
                   CircularBuffer& buffer,
                   CaptureQueue& capture_queue,
                   EventLogger& logger)
    : config_{config},
      buffer_{buffer},
      capture_queue_{capture_queue},
      logger_{logger},
      armed_{true},
      next_alarm_id_{1},
      history_{},
      open_captures_{} {}

void Detector::operator()() {
    Sample sample{};
    while (buffer_.try_pop(sample)) {
        const bool triggered{check_rising_edge(sample.value)};
        OpenCapture new_capture{};
        if (triggered) {
            new_capture = start_capture(sample);
        }

        std::vector<OpenCapture> remaining{};
        for (OpenCapture& open : open_captures_) {
            open.capture.samples.push_back(sample);
            if (sample.sample_index >= open.end_index) {
                emit_capture(open.capture);
            } else {
                remaining.push_back(open);
            }
        }

        if (triggered) {
            if (config_.post_samples == 0) {
                emit_capture(new_capture.capture);
            } else {
                remaining.push_back(new_capture);
            }
        }

        open_captures_ = remaining;
        update_history(sample);
    }

    for (const OpenCapture& open : open_captures_) {
        emit_capture(open.capture);
    }
    open_captures_.clear();
    capture_queue_.set_done();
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

Detector::OpenCapture Detector::start_capture(const Sample& trigger_sample) {
    const int alarm_id{next_alarm_id_};
    ++next_alarm_id_;

    logger_.log(EventType::alarm, alarm_id, trigger_sample.sample_index);

    OpenCapture open{};
    open.capture.alarm_id = alarm_id;
    open.capture.trigger_index = trigger_sample.sample_index;
    open.end_index = trigger_sample.sample_index + config_.post_samples;

    for (const Sample& prev : history_) {
        open.capture.samples.push_back(prev);
    }
    open.capture.samples.push_back(trigger_sample);
    return open;
}

void Detector::emit_capture(const Capture& capture) {
    logger_.log(EventType::ready, capture.alarm_id, capture.trigger_index);
    capture_queue_.push(capture);
}

void Detector::update_history(const Sample& sample) {
    if (config_.pre_samples <= 0) {
        return;
    }

    history_.push_back(sample);
    if (history_.size() > static_cast<std::size_t>(config_.pre_samples)) {
        history_.pop_front();
    }
}
