#include "Sampler.h"

#include <cmath>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <thread>

#include "Types.h"

namespace {

bool is_whitespace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

std::string trim(const std::string& text) {
    std::size_t start{0};
    while (start < text.size() && is_whitespace(text[start])) {
        ++start;
    }

    std::size_t end{text.size()};
    while (end > start && is_whitespace(text[end - 1])) {
        --end;
    }

    return text.substr(start, end - start);
}

}  // namespace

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
        const std::string cleaned{trim(line)};
        if (cleaned.empty()) {
            continue;
        }

        std::istringstream iss{cleaned};
        double parsed{0.0};
        char trailing{'\0'};
        if (!(iss >> parsed) || (iss >> trailing) || !std::isfinite(parsed)) {
            std::cerr << "Error: invalid numeric sample '" << cleaned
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
