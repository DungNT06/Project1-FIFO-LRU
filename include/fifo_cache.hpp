#ifndef FIFO_CACHE_HPP
#define FIFO_CACHE_HPP

#include "cache_policy.hpp"
#include <unordered_map>
#include <stdexcept>

class FIFOCache : public ICachePolicy {
private:
    struct Node {
        int key;
        Node* next;
        explicit Node(int k) : key(k), next(nullptr) {}
    };

    size_t capacity_;
    Node* head_; // Phần tử cũ nhất (sẽ bị đẩy ra đầu tiên)
    Node* tail_; // Phần tử mới nhất vừa nạp vào
    std::unordered_map<int, Node*> map_;
    CacheStats stats_;

    void clear_nodes() {
        Node* curr = head_;
        while (curr != nullptr) {
            Node* temp = curr;
            curr = curr->next;
            delete temp;
        }
        head_ = nullptr;
        tail_ = nullptr;
        map_.clear();
    }

public:
    explicit FIFOCache(size_t capacity)
        : capacity_(capacity), head_(nullptr), tail_(nullptr) {
        if (capacity == 0) {
            throw std::invalid_argument("Cache capacity must be greater than 0");
        }
        stats_.capacity = capacity_;
    }

    ~FIFOCache() override {
        clear_nodes();
    }

    bool access(int key) override {
        stats_.total_requests++;

        if (map_.find(key) != map_.end()) {
            stats_.hits++;
            return true;
        }

        stats_.misses++;

        if (map_.size() == capacity_) {
            Node* oldest = head_;
            map_.erase(oldest->key);
            head_ = head_->next;
            if (head_ == nullptr) {
                tail_ = nullptr;
            }
            delete oldest;
            stats_.evictions++;
        }

        // Nạp phần tử mới vào cuối hàng đợi (tail_)
        Node* new_node = new Node(key);
        if (tail_ == nullptr) {
            head_ = tail_ = new_node;
        } else {
            tail_->next = new_node;
            tail_ = new_node;
        }
        map_[key] = new_node;
        return false;
    }

    void reset() override {
        clear_nodes();
        stats_ = CacheStats{};
        stats_.capacity = capacity_;
    }

    std::vector<int> get_current_state() const override {
        std::vector<int> state;
        state.reserve(map_.size());
        Node* curr = head_;
        while (curr != nullptr) {
            state.push_back(curr->key);
            curr = curr->next;
        }
        return state;
    }

    CacheStats get_stats() const override {
        return stats_;
    }

    std::string name() const override {
        return "FIFO";
    }
};

#endif
