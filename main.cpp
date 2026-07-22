/*
 * Distributed Key-Value Storage & Loading System
 * ================================================
 * 
 * Algorithm overview:
 * 1. Load config (schema + cluster size) from file.
 * 2. Generate data files (~100MB each) on each node with some cross-node duplicates.
 * 3. Each node reads its local data file.
 * 4. Each node determines ownership of every record using FNV-1a hash mod num_nodes.
 *    - Records owned locally are kept.
 *    - Records owned by other nodes are sent via mock network (simulated send/recv).
 * 5. Each node receives incoming records from other nodes.
 * 6. Print statistics and verify ownership correctness.
 *
 * Distribution strategy:
 *   FNV-1a hash of the primary key (first column) modulo num_nodes.
 *   This provides uniform distribution with O(1) lookup per record.
 *   No replication - each record lives on exactly one node.
 */

#include "config.h"
#include "data_generator.h"
#include "node.h"
#include "mock_network.h"
#include <iostream>
#include <vector>
#include <memory>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#define MKDIR(path) mkdir(path, 0755)
#endif

int main(int argc, char* argv[]) {
    std::string config_path = (argc > 1) ? argv[1] : "cluster.cfg";

    // --- Step 1: Schema Setup ---
    std::cout << "=== STEP 1: Loading Configuration ===" << std::endl;
    Config cfg;
    if (!cfg.load(config_path)) {
        std::cerr << "Failed to load configuration. Exiting." << std::endl;
        return 1;
    }
    std::cout << "Cluster: " << cfg.num_nodes << " nodes, "
              << cfg.columns.size() << " columns in schema." << std::endl;

    // Create data directory
    MKDIR(cfg.data_dir.c_str());

    // --- Step 2: Data Preparation ---
    std::cout << "\n=== STEP 2: Generating Data Files ===" << std::endl;
    std::vector<std::string> data_files;
    for (int i = 0; i < cfg.num_nodes; ++i) {
        std::string path = generate_data_file(cfg, i);
        data_files.push_back(path);
    }

    // --- Step 3: Cluster Start ---
    std::cout << "\n=== STEP 3: Starting Cluster ===" << std::endl;
    MockNetworkLayer::instance().reset();
    std::vector<std::unique_ptr<Node>> nodes;
    for (int i = 0; i < cfg.num_nodes; ++i) {
        nodes.push_back(std::unique_ptr<Node>(new Node(i, cfg)));
        std::cout << "[Cluster] Node " << i << " started." << std::endl;
    }

    // --- Step 4: Local Reading ---
    std::cout << "\n=== STEP 4: Reading Local Data ===" << std::endl;
    for (int i = 0; i < cfg.num_nodes; ++i) {
        nodes[i]->read_local_data(data_files[i]);
    }

    // --- Step 5: Record Transfer ---
    std::cout << "\n=== STEP 5: Distributing Records ===" << std::endl;
    // First, all nodes send their non-owned records
    for (int i = 0; i < cfg.num_nodes; ++i) {
        nodes[i]->distribute_records();
    }
    // Then, all nodes receive transferred records
    for (int i = 0; i < cfg.num_nodes; ++i) {
        nodes[i]->receive_records();
    }

    // --- Step 6: Statistics ---
    std::cout << "\n=== STEP 6: Statistics ===" << std::endl;
    size_t total = 0;
    for (int i = 0; i < cfg.num_nodes; ++i) {
        nodes[i]->print_statistics();
        total += nodes[i]->record_count();
    }
    std::cout << "Total records across cluster: " << total << std::endl;

    // --- Step 7: Verification ---
    std::cout << "\n=== STEP 7: Verification ===" << std::endl;
    bool all_ok = true;
    for (int i = 0; i < cfg.num_nodes; ++i) {
        if (!nodes[i]->verify_ownership()) {
            all_ok = false;
        }
    }
    if (all_ok) {
        std::cout << "\n*** ALL VERIFICATIONS PASSED - Load job complete! ***" << std::endl;
    } else {
        std::cerr << "\n*** VERIFICATION FAILURES DETECTED ***" << std::endl;
        return 1;
    }

    return 0;
}