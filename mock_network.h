#pragma once
#include <string>
#include <vector>
#include <queue>
#include <mutex>
#include <map>
#include <cstring>
#include <iostream>

// Mock socket infrastructure simulating POSIX/Berkeley sockets.
// Each "connection" is identified by a pair (src_node, dst_node).
// Data sent via send() is buffered and retrieved via recv() on the other end.

class MockNetworkLayer {
public:
    static MockNetworkLayer& instance() {
        static MockNetworkLayer inst;
        return inst;
    }

    // Mock connect(): establishes a logical link from src to dst
    int mock_connect(int src_node, int dst_node) {
        int fd = next_fd_++;
        fd_to_route_[fd] = {src_node, dst_node};
        return fd; // returns a mock file descriptor
    }

    // Mock send(): enqueue data for the destination node
    int mock_send(int fd, const char* data, int len) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = fd_to_route_.find(fd);
        if (it == fd_to_route_.end()) return -1;
        int dst = it->second.second;
        int src = it->second.first;
        auto& q = buffers_[{src, dst}];
        q.insert(q.end(), data, data + len);
        return len;
    }

    // Mock recv(): dequeue data destined for dst_node from src_node
    int mock_recv(int src_node, int dst_node, char* buf, int max_len) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto& q = buffers_[{src_node, dst_node}];
        if (q.empty()) return 0;
        int to_read = std::min(max_len, static_cast<int>(q.size()));
        std::memcpy(buf, q.data(), to_read);
        q.erase(q.begin(), q.begin() + to_read);
        return to_read;
    }

    // Check if there is pending data for a given route
    bool has_data(int src_node, int dst_node) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = buffers_.find({src_node, dst_node});
        return it != buffers_.end() && !it->second.empty();
    }

    void reset() {
        std::lock_guard<std::mutex> lock(mtx_);
        buffers_.clear();
        fd_to_route_.clear();
        next_fd_ = 100;
    }

private:
    MockNetworkLayer() = default;
    std::mutex mtx_;
    int next_fd_ = 100;
    std::map<int, std::pair<int,int>> fd_to_route_;              // fd -> (src, dst)
    std::map<std::pair<int,int>, std::vector<char>> buffers_;    // (src, dst) -> data
};