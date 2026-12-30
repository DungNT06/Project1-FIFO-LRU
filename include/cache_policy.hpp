#ifndef CACHE_POLICY_HPP
#define CACHE_POLICY_HPP

#include <vector>
#include <string>
#include <cstddef>

struct CacheStats {
    size_t capacity = 0;
    size_t total_requests = 0;
    size_t hits = 0;
    size_t misses = 0;
    size_t evictions = 0;
    double elapsed_time_us = 0.0;

    double hit_ratio() const {
        return total_requests > 0
            ? (static_cast<double>(hits) / total_requests) * 100.0
            : 0.0;
    }

    double miss_ratio() const {
        return total_requests > 0
            ? (static_cast<double>(misses) / total_requests) * 100.0
            : 0.0;
    }
};

class ICachePolicy {
public:
    virtual ~ICachePolicy() = default;
    virtual bool access(int key) = 0;
    virtual void reset() = 0;
    virtual std::vector<int> get_current_state() const = 0;
    virtual CacheStats get_stats() const = 0;
    virtual std::string name() const = 0;
};

#endif