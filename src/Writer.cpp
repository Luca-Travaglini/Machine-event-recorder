#include "Writer.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>

Writer::Writer(const std::string& output_dir,
               int write_ms,
               CaptureQueue& capture_queue,
               EventLogger& logger)
    : output_dir_{output_dir},
      write_ms_{write_ms},
      capture_queue_{capture_queue},
      logger_{logger} {}

void Writer::operator()() {
    Capture capture{};
    while (capture_queue_.try_pop(capture)) {
        logger_.log(EventType::write_start, capture.alarm_id, capture.trigger_index);

        if (write_ms_ > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds{write_ms_});
        }

        if (write_capture(capture)) {
            logger_.log(EventType::saved, capture.alarm_id, capture.trigger_index);
        }
    }
}

bool Writer::write_capture(const Capture& capture) const {
    std::ostringstream filename{};
    filename << "capture_" << capture.alarm_id << ".csv";
    const std::filesystem::path file_path{
        std::filesystem::path{output_dir_} / filename.str()};

    std::ofstream out{file_path};
    if (!out.is_open()) {
        std::cerr << "Error: unable to write capture file '"
                  << file_path.string() << "'.\n";
        return false;
    }

    if (capture.has_temperature) {
        out << "sample_index,sensor,value\n";
        for (const CaptureSample& sample : capture.samples) {
            out << sample.sample_index << ','
                << sensor_to_string(sample.sensor) << ','
                << sample.value << '\n';
        }
    } else {
        out << "sample_index,value\n";
        for (const CaptureSample& sample : capture.samples) {
            out << sample.sample_index << ',' << sample.value << '\n';
        }
    }

    out.flush();
    out.close();
    if (out.fail()) {
        std::cerr << "Error: failed while saving capture file '"
                  << file_path.string() << "'.\n";
        return false;
    }

    return true;
}

const char* Writer::sensor_to_string(SensorType sensor) {
    switch (sensor) {
        case SensorType::temperature:
            return "temperature";
        case SensorType::vibrations:
            return "vibrations";
    }
    return "unknown";
}
