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
             CircularBuffer& buffer,
             CaptureQueue& capture_queue,
             EventLogger& logger);

    void operator()();

private:
    struct OpenCapture {
        Capture capture{};
        int end_index{0};
    };

    bool check_rising_edge(double value);
    OpenCapture start_capture(const Sample& trigger_sample);
    void emit_capture(const Capture& capture);
    void update_history(const Sample& sample);

    const Config& config_;
    CircularBuffer& buffer_;
    CaptureQueue& capture_queue_;
    EventLogger& logger_;
    bool armed_;
    int next_alarm_id_;
    std::deque<Sample> history_;
    std::vector<OpenCapture> open_captures_;
};

#endif
