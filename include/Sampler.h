#ifndef SAMPLER_H
#define SAMPLER_H

#include <chrono>
#include <fstream>
#include <string>

#include "CircularBuffer.h"

class Sampler {
public:
    Sampler(const std::string& csv_path,
            int sample_ms,
            std::chrono::steady_clock::time_point start_time,
            CircularBuffer& buffer);

    void operator()();

private:
    bool read_next_value(std::ifstream& in, double& out_value) const;
    void wait_for_sample_slot(int sample_index) const;

    std::string csv_path_;
    int sample_ms_;
    std::chrono::steady_clock::time_point start_time_;
    CircularBuffer& buffer_;
};

#endif
