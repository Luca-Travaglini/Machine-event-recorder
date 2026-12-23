#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>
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

    Config config{};
    if (!load_config((input_path / "config.txt").string(), config)) {
        return EXIT_FAILURE;
    }

    const std::string output_dir{output_path.string()};
    if (!prepare_output_dir(output_dir)) {
        return EXIT_FAILURE;
    }

    const std::filesystem::path temp_file{input_path / "temperature.csv"};
    std::error_code ec{};
    const bool has_temperature{std::filesystem::exists(temp_file, ec) && !ec};

    const auto start_time = std::chrono::steady_clock::now();
    EventLogger logger{(output_path / "events.csv").string(), start_time};
    if (!logger.is_open()) {
        return EXIT_FAILURE;
    }

    const std::size_t buffer_capacity{
        static_cast<std::size_t>(config.pre_samples) +
        static_cast<std::size_t>(config.post_samples) + 1};
    const std::string vib_path{(input_path / "vibrations.csv").string()};
    CircularBuffer vib_buffer{buffer_capacity};
    CaptureQueue capture_queue{};

    if (has_temperature) {
        CircularBuffer temp_buffer{buffer_capacity};
        std::thread vib_sampler{Sampler{vib_path, config.sample_ms, start_time, vib_buffer}};
        std::thread temp_sampler{Sampler{temp_file.string(), config.sample_ms, start_time, temp_buffer}};
        std::thread detector{Detector{config, vib_buffer, &temp_buffer, capture_queue, logger}};
        std::thread writer{Writer{output_dir, config.write_ms, capture_queue, logger}};

        vib_sampler.join();
        temp_sampler.join();
        detector.join();
        writer.join();
    } else {
        std::thread vib_sampler{Sampler{vib_path, config.sample_ms, start_time, vib_buffer}};
        std::thread detector{Detector{config, vib_buffer, nullptr, capture_queue, logger}};
        std::thread writer{Writer{output_dir, config.write_ms, capture_queue, logger}};

        vib_sampler.join();
        detector.join();
        writer.join();
    }

    return EXIT_SUCCESS;
}
