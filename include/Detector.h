#ifndef DETECTOR_H
#define DETECTOR_H

#include <deque>
#include <vector>

#include "CaptureQueue.h"
#include "CircularBuffer.h"
#include "EventLogger.h"
#include "Types.h"

class Detector {
public:
    Detector(const Config& config,
             CircularBuffer& vib_buffer,
             CircularBuffer* temp_buffer,
             CaptureQueue& capture_queue,
             EventLogger& logger);

    void operator()();

private:
    struct OpenCapture {
        int alarm_id{0};
        int trigger_index{0};
        int start_index{0};
        int end_index{0};
        std::vector<Sample> vib_samples{};
        std::vector<Sample> temp_samples{};
    };

    bool check_rising_edge(double value);
    void process_vibration(const Sample& vib);
    void process_temperature(const Sample& temp);
    OpenCapture start_capture(const Sample& trigger_sample);
    void flush_ready_captures(bool vib_done, bool temp_done);
    Capture build_capture(const OpenCapture& open) const;
    void update_history(std::deque<Sample>& history, const Sample& sample) const;

    const Config& config_;
    CircularBuffer& vib_buffer_;
    CircularBuffer* temp_buffer_;
    CaptureQueue& capture_queue_;
    EventLogger& logger_;
    bool armed_{true};
    int next_alarm_id_{1};
    int last_vib_index_{-1};
    int last_temp_index_{-1};
    std::deque<Sample> vib_history_{};
    std::deque<Sample> temp_history_{};
    std::vector<OpenCapture> open_captures_{};
};

#endif
