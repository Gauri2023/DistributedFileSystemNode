#include "config.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <algorithm>

bool Config::load(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open config file: " << filepath << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        // Skip empty lines and comments
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string key;
        iss >> key;

        if (key == "num_nodes") {
            iss >> num_nodes;
            if (num_nodes < 1 || num_nodes > 5) {
                std::cerr << "Error: num_nodes must be 1..5" << std::endl;
                return false;
            }
        } else if (key == "data_dir") {
            iss >> data_dir;
        } else if (key == "target_file_size_mb") {
            iss >> target_file_size_mb;
        } else if (key == "column") {
            // Format: column <name> <type>
            std::string name, type_str;
            iss >> name >> type_str;
            DataType dt = (type_str == "int32") ? DataType::Int32 : DataType::String;
            columns.push_back({name, dt});
        }
    }

    if (columns.empty()) {
        std::cerr << "Error: No columns defined in schema" << std::endl;
        return false;
    }
    return true;
}