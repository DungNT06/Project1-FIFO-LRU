#ifndef LRU_CACHE_HPP
#define LRU_CACHE_HPP

#include "cache_policy.hpp"
#include <unordered_map>
#include <stdexcept>

class LRUCache : public ICachePolicy {
private:
    struct Node {
        int key;
        Node* prev;
        Node* next;
        explicit Node(int k) : key(k), prev(nullptr), next(nullptr) {}
    };

    size_t capacity_;
    Node* dummy_head_;
    Node* dummy_tail_;
    std::unordered_map<int, Node*> map_;
    CacheStats stats_;

    void remove_node(Node* node) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }

    void insert_to_front(Node* node) {
        node->next = dummy_head_->next;
        node->prev = dummy_head_;
        dummy_head_->next->prev = node;
        dummy_head_->next = node;
    }

    void clear_nodes() {
        Node* curr = dummy_head_->next;
        while (curr != dummy_tail_) {
            Node* temp = curr;
            curr = curr->next;
            delete temp;
        }
        dummy_head_->next = dummy_tail_;
        dummy_tail_->prev = dummy_head_;
        map_.clear();
    }

public:
    explicit LRUCache(size_t capacity) : capacity_(capacity) {
        if (capacity == 0) {
            throw std::invalid_argument("Cache capacity must be greater than 0");
        }
        dummy_head_ = new Node(-1);
        dummy_tail_ = new Node(-1);
        dummy_head_->next = dummy_tail_;
        dummy_tail_->prev = dummy_head_;
        stats_.capacity = capacity_;
    }

    ~LRUCache() override {
        clear_nodes();
        delete dummy_head_;
        delete dummy_tail_;
    }

    bool access(int key) override {
        stats_.total_requests++;

        auto it = map_.find(key);
        if (it != map_.end()) {
            stats_.hits++;
            Node* node = it->second;
            remove_node(node);
            insert_to_front(node);
            return true;
        }

        stats_.misses++;

        if (map_.size() == capacity_) {
            Node* lru_node = dummy_tail_->prev;
            remove_node(lru_node);
            map_.erase(lru_node->key);
            delete lru_node;
            stats_.evictions++;
        }

        // Tạo nút mới và đưa lên đầu (MRU)
        Node* new_node = new Node(key);
        insert_to_front(new_node);
        map_[key] = new_node;
        return false;
    }

    void reset() override {
        clear_nodes();
        stats_ = CacheStats{};
        stats_.capacity = capacity_;
    }

    // Trả về danh sách từ mới dùng nhất (MRU) đến lâu chưa dùng nhất (LRU)
    std::vector<int> get_current_state() const override {
        std::vector<int> state;
        state.reserve(map_.size());
        Node* curr = dummy_head_->next;
        while (curr != dummy_tail_) {
            state.push_back(curr->key);
            curr = curr->next;
        }
        return state;
    }

    CacheStats get_stats() const override {
        return stats_;
    }

    std::string name() const override {
        return "LRU";
    }
};

#endif
