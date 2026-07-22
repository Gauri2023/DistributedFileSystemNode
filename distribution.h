#pragma once
#include <string>
#include <cstdint>
#include <functional>

// Determines which node (0-based) owns a given key.
// Uses a simple hash-mod distribution for even spread.
inline int get_owner_node(const std::string& key, int num_nodes) {
    // FNV-1a hash for good distribution
    uint64_t hash = 14695981039346656037ULL;
    for (char c : key) {
        hash ^= static_cast<uint64_t>(c);
        hash *= 1099511628211ULL;
    }
    return static_cast<int>(hash % static_cast<uint64_t>(num_nodes));
}