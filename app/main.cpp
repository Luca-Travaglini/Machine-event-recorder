#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>

#include "CircularBuffer.h"
#include "ConfigLoader.h"
#include "Detector.h"
#include "Sampler.h"
#include "Types.h"

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Usage: " << argv[0] << " [base_dir]\n";
        return EXIT_FAILURE;
    }

    const std::string base_dir{(argc == 2) ? argv[1] : "."};
    const std::filesystem::path base_path{base_dir};
    const std::string config_path{(base_path / "config.txt").string()};
    const std::string vibrations_path{(base_path / "vibrations.csv").string()};

    Config config{};
    if (!load_config(config_path, config)) {
        return EXIT_FAILURE;
    }

    if (!prepare_output_dir(base_dir)) {
        return EXIT_FAILURE;
    }

    const std::size_t buffer_capacity{
        static_cast<std::size_t>(config.pre_samples + config.post_samples + 1)};
    CircularBuffer buffer{buffer_capacity};

    const auto start_time = std::chrono::steady_clock::now();

    std::thread sampler_thread{
        Sampler{vibrations_path, config.sample_ms, start_time, buffer}};
    std::thread detector_thread{Detector{config, buffer}};

    sampler_thread.join();
    detector_thread.join();

    return EXIT_SUCCESS;
}
