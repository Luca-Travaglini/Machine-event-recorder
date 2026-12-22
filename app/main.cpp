#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>

#include "CaptureQueue.h"
#include "CircularBuffer.h"
#include "ConfigLoader.h"
#include "Detector.h"
#include "EventLogger.h"
#include "Sampler.h"
#include "Types.h"
#include "Writer.h"

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Usage: " << argv[0] << " [input_dir]\n";
        return EXIT_FAILURE;
    }

    const std::filesystem::path input_path{(argc == 2) ? argv[1] : "."};
    const std::string config_path{(input_path / "config.txt").string()};
    const std::string vibrations_path{(input_path / "vibrations.csv").string()};

    std::filesystem::path output_path{"output"};
    if (argc == 2) {
        const std::filesystem::path norm_input{input_path.lexically_normal()};
        std::filesystem::path folder_name{norm_input.filename()};
        if (folder_name.empty()) {
            folder_name = norm_input.parent_path().filename();
        }
        if (!folder_name.empty() && folder_name != "." && folder_name != "..") {
            output_path /= folder_name;
        }
    }

    const std::string output_dir{output_path.string()};
    const std::string events_path{(output_path / "events.csv").string()};

    Config config{};
    if (!load_config(config_path, config)) {
        return EXIT_FAILURE;
    }

    if (!prepare_output_dir(output_dir)) {
        return EXIT_FAILURE;
    }

    const auto start_time = std::chrono::steady_clock::now();

    EventLogger logger{events_path, start_time};
    if (!logger.is_open()) {
        return EXIT_FAILURE;
    }

    const std::size_t buffer_capacity{
        static_cast<std::size_t>(config.pre_samples) +
        static_cast<std::size_t>(config.post_samples) + 1};
    CircularBuffer buffer{buffer_capacity};
    CaptureQueue capture_queue{};

    std::thread sampler_thread{
        Sampler{vibrations_path, config.sample_ms, start_time, buffer}};
    std::thread detector_thread{Detector{config, buffer, capture_queue, logger}};
    std::thread writer_thread{Writer{output_dir, config.write_ms, capture_queue, logger}};

    sampler_thread.join();
    detector_thread.join();
    writer_thread.join();

    return EXIT_SUCCESS;
}
