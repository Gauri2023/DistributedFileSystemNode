#pragma once
#include "config.h"
#include <string>

// Generates a data file of at least target_size_mb for the given node.
// Records may contain duplicates across nodes (simulating real ingestion).
// Returns the file path created.
std::string generate_data_file(const Config& cfg, int node_id);