#include "Detector.h"

#include <cstddef>

Detector::Detector(const Config& config,
                   CircularBuffer& vib_buffer,
                   CircularBuffer* temp_buffer,
                   CaptureQueue& capture_queue,
                   EventLogger& logger)
    : config_{config},
      vib_buffer_{vib_buffer},
      temp_buffer_{temp_buffer},
      capture_queue_{capture_queue},
      logger_{logger} {}

void Detector::operator()() {
    bool vib_done{false};
    bool temp_done{temp_buffer_ == nullptr};

    while (!vib_done || !temp_done) {
        if (!vib_done) {
            Sample vib{};
            if (vib_buffer_.try_pop(vib)) {
                process_vibration(vib);
            } else {
                vib_done = true;
            }
        }

        if (!temp_done) {
            Sample temp{};
            if (temp_buffer_->try_pop(temp)) {
                process_temperature(temp);
            } else {
                temp_done = true;
            }
        }

        flush_ready_captures(vib_done, temp_done);
    }

    capture_queue_.set_done();
}

void Detector::process_vibration(const Sample& vib) {
    const std::size_t existing{open_captures_.size()};
    if (check_rising_edge(vib.value)) {
        open_captures_.push_back(start_capture(vib));
    }

    for (std::size_t i{0}; i < existing; ++i) {
        if (vib.sample_index <= open_captures_[i].end_index) {
            open_captures_[i].vib_samples.push_back(vib);
        }
    }

    last_vib_index_ = vib.sample_index;
    update_history(vib_history_, vib);
}

void Detector::process_temperature(const Sample& temp) {
    for (OpenCapture& open : open_captures_) {
        if (temp.sample_index >= open.start_index && temp.sample_index <= open.end_index) {
            open.temp_samples.push_back(temp);
        }
    }

    last_temp_index_ = temp.sample_index;
    update_history(temp_history_, temp);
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
    const int alarm_id{next_alarm_id_++};
    logger_.log(EventType::alarm, alarm_id, trigger_sample.sample_index);

    OpenCapture open{};
    open.alarm_id = alarm_id;
    open.trigger_index = trigger_sample.sample_index;
    open.start_index = trigger_sample.sample_index - config_.pre_samples;
    open.end_index = trigger_sample.sample_index + config_.post_samples;

    open.vib_samples.assign(vib_history_.begin(), vib_history_.end());
    open.vib_samples.push_back(trigger_sample);

    for (const Sample& prev_temp : temp_history_) {
        if (prev_temp.sample_index >= open.start_index &&
            prev_temp.sample_index <= open.end_index) {
            open.temp_samples.push_back(prev_temp);
        }
    }

    return open;
}

void Detector::flush_ready_captures(bool vib_done, bool temp_done) {
    std::vector<OpenCapture> remaining{};
    for (const OpenCapture& open : open_captures_) {
        const bool vib_ready{vib_done || last_vib_index_ >= open.end_index};
        const bool temp_ready{temp_done || last_temp_index_ >= open.end_index};
        if (vib_ready && temp_ready) {
            const Capture capture{build_capture(open)};
            logger_.log(EventType::ready, capture.alarm_id, capture.trigger_index);
            capture_queue_.push(capture);
        } else {
            remaining.push_back(open);
        }
    }
    open_captures_ = remaining;
}

Capture Detector::build_capture(const OpenCapture& open) const {
    Capture capture{open.alarm_id, open.trigger_index, temp_buffer_ != nullptr, {}};
    std::size_t ti{0};
    std::size_t vi{0};

    while (ti < open.temp_samples.size() || vi < open.vib_samples.size()) {
        const bool take_temp{
            ti < open.temp_samples.size() &&
            (vi >= open.vib_samples.size() ||
             open.temp_samples[ti].sample_index <= open.vib_samples[vi].sample_index)};
        if (take_temp) {
            const Sample& s{open.temp_samples[ti++]};
            capture.samples.push_back(
                CaptureSample{s.sample_index, SensorType::temperature, s.value});
        } else {
            const Sample& s{open.vib_samples[vi++]};
            capture.samples.push_back(
                CaptureSample{s.sample_index, SensorType::vibrations, s.value});
        }
    }

    return capture;
}

void Detector::update_history(std::deque<Sample>& history, const Sample& sample) const {
    if (config_.pre_samples <= 0) {
        return;
    }
    history.push_back(sample);
    if (history.size() > static_cast<std::size_t>(config_.pre_samples)) {
        history.pop_front();
    }
}
