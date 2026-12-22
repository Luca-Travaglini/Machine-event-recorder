#include "Sampler.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#include "Types.h"

Sampler::Sampler(const std::string& csv_path,
                 int sample_ms,
                 std::chrono::steady_clock::time_point start_time,
                 CircularBuffer& buffer)
    : csv_path_{csv_path},
      sample_ms_{sample_ms},
      start_time_{start_time},
      buffer_{buffer} {}

void Sampler::operator()() {
    std::ifstream in{csv_path_};
    if (!in.is_open()) {
        std::cerr << "Error: unable to open input file '" << csv_path_ << "'.\n";
        buffer_.set_done();
        return;
    }

    std::string header{};
    if (!std::getline(in, header)) {
        std::cerr << "Error: input file '" << csv_path_ << "' is empty.\n";
        buffer_.set_done();
        return;
    }

    int sample_index{0};
    double value{0.0};
    while (read_next_value(in, value)) {
        wait_for_sample_slot(sample_index);
        Sample sample{sample_index, value};
        buffer_.push(sample);
        ++sample_index;
    }

    buffer_.set_done();
}

bool Sampler::read_next_value(std::ifstream& in, double& out_value) const {
    std::string line{};
    while (std::getline(in, line)) {
        if (line.find_first_not_of(" \t\r") == std::string::npos) {
            continue;
        }

        std::istringstream iss{line};
        double parsed{0.0};
        char trailing{'\0'};
        if (!(iss >> parsed) || (iss >> trailing) || !std::isfinite(parsed)) {
            std::cerr << "Error: invalid numeric sample '" << line
                      << "' in '" << csv_path_ << "'.\n";
            return false;
        }

        out_value = parsed;
        return true;
    }

    return false;
}

void Sampler::wait_for_sample_slot(int sample_index) const {
    if (sample_index <= 0) {
        return;
    }

    const long long offset_ms{static_cast<long long>(sample_index) * sample_ms_};
    const auto target_time = start_time_ + std::chrono::milliseconds{offset_ms};
    std::this_thread::sleep_until(target_time);
}
