#include "ConfigLoader.h"

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>

bool load_config(const std::string& file_path, Config& out_config) {
    std::ifstream in{file_path};
    if (!in.is_open()) {
        std::cerr << "Error: unable to open config file '" << file_path << "'.\n";
        return false;
    }

    Config cfg{};
    cfg.pre_samples = -1;
    cfg.post_samples = -1;
    cfg.write_ms = -1;

    std::string line{};
    while (std::getline(in, line)) {
        const std::size_t eq_pos{line.find('=')};
        if (eq_pos == std::string::npos) {
            continue;
        }

        const std::string key{line.substr(0, eq_pos)};
        std::istringstream value_stream{line.substr(eq_pos + 1)};
        char trailing{'\0'};
        bool parse_ok{true};

        if (key == "threshold") {
            parse_ok = (value_stream >> cfg.threshold) && !(value_stream >> trailing);
        } else if (key == "pre_samples") {
            parse_ok = (value_stream >> cfg.pre_samples) && !(value_stream >> trailing);
        } else if (key == "post_samples") {
            parse_ok = (value_stream >> cfg.post_samples) && !(value_stream >> trailing);
        } else if (key == "sample_ms") {
            parse_ok = (value_stream >> cfg.sample_ms) && !(value_stream >> trailing);
        } else if (key == "write_ms") {
            parse_ok = (value_stream >> cfg.write_ms) && !(value_stream >> trailing);
        }

        if (!parse_ok) {
            std::cerr << "Error: invalid value for key '" << key
                      << "' in '" << file_path << "'.\n";
            return false;
        }
    }

    if (!std::isfinite(cfg.threshold) || cfg.threshold <= 0.0 ||
        cfg.pre_samples < 0 || cfg.post_samples < 0 ||
        cfg.sample_ms <= 0 || cfg.write_ms < 0) {
        std::cerr << "Error: invalid configuration values in '" << file_path << "'.\n";
        return false;
    }

    out_config = cfg;
    return true;
}

bool prepare_output_dir(const std::string& output_dir) {
    if (output_dir.empty()) {
        std::cerr << "Error: output directory path cannot be empty.\n";
        return false;
    }

    std::error_code ec{};
    std::filesystem::create_directories(std::filesystem::path{output_dir}, ec);
    if (ec) {
        std::cerr << "Error: failed to prepare '" << output_dir
                  << "': " << ec.message() << '\n';
        return false;
    }

    return true;
}
