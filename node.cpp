#include "node.h"
#include "distribution.h"
#include "mock_network.h"
#include <fstream>
#include <iostream>
#include <sstream>

Node::Node(int node_id, const Config& cfg)
    : node_id_(node_id), cfg_(cfg) {}

void Node::read_local_data(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[Node " << node_id_ << "] Error: Cannot open data file: " << filepath << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        Record rec = deserialize_record(line, cfg_.columns);
        local_records_.push_back(std::move(rec));
    }

    std::cout << "[Node " << node_id_ << "] Read " << local_records_.size()
              << " records from local file." << std::endl;
}

void Node::distribute_records() {
    auto& net = MockNetworkLayer::instance();
    size_t kept = 0, transferred = 0;

    for (auto& rec : local_records_) {
        int owner = get_owner_node(rec.key(), cfg_.num_nodes);
        if (owner == node_id_) {
            // This node owns the record; keep it locally
            owned_records_.push_back(std::move(rec));
            ++kept;
        } else {
            // Transfer to the owning node via mock network
            std::string serialized = serialize_record(rec) + "\n";
            int fd = net.mock_connect(node_id_, owner);
            net.mock_send(fd, serialized.c_str(), static_cast<int>(serialized.size()));
            ++transferred;
        }
    }
    local_records_.clear();

    std::cout << "[Node " << node_id_ << "] Distribution: kept=" << kept
              << ", transferred=" << transferred << std::endl;
}

void Node::receive_records() {
    auto& net = MockNetworkLayer::instance();

    // Receive data from all other nodes
    for (int src = 0; src < cfg_.num_nodes; ++src) {
        if (src == node_id_) continue;

        // Drain all data from src -> this node
        std::string accumulated;
        char buf[4096];
        while (net.has_data(src, node_id_)) {
            int n = net.mock_recv(src, node_id_, buf, sizeof(buf));
            if (n <= 0) break;
            accumulated.append(buf, n);
        }

        // Parse received records
        std::istringstream ss(accumulated);
        std::string line;
        while (std::getline(ss, line)) {
            if (line.empty()) continue;
            Record rec = deserialize_record(line, cfg_.columns);
            owned_records_.push_back(std::move(rec));
        }
    }

    std::cout << "[Node " << node_id_ << "] After receive: total owned records = "
              << owned_records_.size() << std::endl;
}

void Node::print_statistics() const {
    std::cout << "[Node " << node_id_ << "] STATISTICS: "
              << owned_records_.size() << " records stored." << std::endl;
}

bool Node::verify_ownership() const {
    for (const auto& rec : owned_records_) {
        int owner = get_owner_node(rec.key(), cfg_.num_nodes);
        if (owner != node_id_) {
            std::cerr << "[Node " << node_id_ << "] VERIFICATION FAILED: record with key '"
                      << rec.key() << "' should be on node " << owner << std::endl;
            return false;
        }
    }
    std::cout << "[Node " << node_id_ << "] VERIFICATION PASSED: all "
              << owned_records_.size() << " records correctly owned." << std::endl;
    return true;
}