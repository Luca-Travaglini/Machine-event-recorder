#ifndef CONFIG_LOADER_H
#define CONFIG_LOADER_H

#include <string>

#include "Types.h"

bool load_config(const std::string& file_path, Config& out_config);
bool prepare_output_dir(const std::string& output_dir);

#endif
