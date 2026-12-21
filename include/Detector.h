#ifndef DETECTOR_H
#define DETECTOR_H

#include "CircularBuffer.h"
#include "Types.h"

class Detector {
public:
    Detector(const Config& config, CircularBuffer& buffer);

    void operator()();

private:
    bool check_rising_edge(double value);

    const Config& config_;
    CircularBuffer& buffer_;
    bool armed_;
    int next_alarm_id_;
    int samples_processed_;
};

#endif
