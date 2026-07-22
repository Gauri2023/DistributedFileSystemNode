#pragma once
#include "config.h"
#include "schema.h"
#include <vector>
#include <string>
#include <map>

// Represents a single mock node in the cluster.
class Node {
public:
    Node(int node_id, const Config& cfg);

    // Step 1: Read local data file into memory
    void read_local_data(const std::string& filepath);

    // Step 2: Distribute records - keep owned, send others via mock network
    void distribute_records();

    // Step 3: Receive records transferred from other nodes
    void receive_records();

    // Step 4: Print statistics
    void print_statistics() const;

    // Verification: confirm all stored records belong to this node
    bool verify_ownership() const;

    int id() const { return node_id_; }
    size_t record_count() const { return owned_records_.size(); }

private:
    int node_id_;
    Config cfg_;
    std::vector<Record> local_records_;   // records read from local file
    std::vector<Record> owned_records_;   // records this node owns
};