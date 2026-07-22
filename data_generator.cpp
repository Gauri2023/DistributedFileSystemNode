#include "data_generator.h"
#include "schema.h"
#include <fstream>
#include <random>
#include <iostream>
#include <sstream>

// Generates random string of given length
static std::string random_string(std::mt19937& rng, int len) {
    static const char charset[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    std::uniform_int_distribution<int> dist(0, sizeof(charset) - 2);
    std::string s;
    s.reserve(len);
    for (int i = 0; i < len; ++i) {
        s += charset[dist(rng)];
    }
    return s;
}

std::string generate_data_file(const Config& cfg, int node_id) {
    std::string filepath = cfg.data_dir + "/node_" + std::to_string(node_id) + "_data.txt";
    std::ofstream out(filepath);
    if (!out.is_open()) {
        std::cerr << "Error: Cannot create data file: " << filepath << std::endl;
        return "";
    }

    // Use node_id as part of seed but allow overlap for duplicates across nodes
    std::mt19937 rng(42 + node_id * 7);
    // A second rng with shared seed to produce some cross-node duplicates
    std::mt19937 rng_shared(42);

    size_t target_bytes = cfg.target_file_size_mb * 1024ULL * 1024ULL;
    size_t bytes_written = 0;
    int record_count = 0;

    while (bytes_written < target_bytes) {
        std::string line;
        // 20% chance to use shared rng (produces duplicates across nodes)
        bool use_shared = (rng() % 5 == 0);
        auto& active_rng = use_shared ? rng_shared : rng;

        for (size_t i = 0; i < cfg.columns.size(); ++i) {
            if (i > 0) line += '|';
            if (cfg.columns[i].type == DataType::Int32) {
                std::uniform_int_distribution<int32_t> dist(0, 10000000);
                line += std::to_string(dist(active_rng));
            } else {
                // String keys: 8-20 chars for primary key, 10-50 for others
                int len = (i == 0) ? std::uniform_int_distribution<int>(8, 20)(active_rng)
                                   : std::uniform_int_distribution<int>(10, 50)(active_rng);
                line += random_string(active_rng, len);
            }
        }
        line += '\n';
        out.write(line.c_str(), line.size());
        bytes_written += line.size();
        ++record_count;
    }

    out.close();
    std::cout << "[DataGen] Node " << node_id << ": generated " << record_count
              << " records (" << (bytes_written / (1024*1024)) << " MB) -> " << filepath << std::endl;
    return filepath;
}