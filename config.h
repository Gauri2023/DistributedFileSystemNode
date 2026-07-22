#pragma once
#include <string>
#include <vector>

// Supported column data types
enum class DataType { String, Int32 };

// A single column in the schema
struct ColumnDef {
    std::string name;
    DataType type;
};

// Cluster and schema configuration loaded from a config file
struct Config {
    int num_nodes;                       // 1..5
    std::vector<ColumnDef> columns;      // schema columns
    std::string data_dir;                // directory for data files
    size_t target_file_size_mb;          // target size per data file

    // Load config from a file. Returns true on success.
    bool load(const std::string& filepath);
};