#include "fifo_cache.hpp"
#include "lru_cache.hpp"
#include "workload_gen.hpp"
#include <charconv>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <vector>

namespace {
int positive(std::string_view text, int limit) {
    int value = 0;
    auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size() ||
        value < 1 || value > limit) {
        throw std::invalid_argument("Expected a positive integer up to " + std::to_string(limit));
    }
    return value;
}

void print_state(const ICachePolicy& cache) {
    std::cout << '[';
    bool first = true;
    for (int key : cache.get_current_state()) {
        if (!first) std::cout << ", ";
        std::cout << key;
        first = false;
    }
    std::cout << ']';
}

void print_result(const ICachePolicy& cache) {
    auto stats = cache.get_stats();
    if (stats.hits + stats.misses != stats.total_requests ||
        stats.evictions != (stats.misses > stats.capacity ? stats.misses - stats.capacity : 0)) {
        throw std::runtime_error("Invalid counters");
    }
    std::cout << cache.name() << " | Hit = " << stats.hits << " (" << std::fixed
              << std::setprecision(2) << stats.hit_ratio() << "%) | Miss = " << stats.misses
              << " | Evictions = " << stats.evictions << '\n';
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 4) {
            std::cerr << "Usage: quick_demo CACHE REQUESTS sample|uniform|locality|sequential\n";
            return 1;
        }
        int capacity = positive(argv[1], WorkloadGenerator::K);
        int count = positive(argv[2], 1000000);
        std::string type = argv[3];
        std::vector<int> keys;
        if (type == "sample") {
            keys = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
            if (count > 12) throw std::invalid_argument("sample supports 1 to 12 requests");
            keys.resize(count);
        } else {
            keys = WorkloadGenerator::generate(type, count, 42);
        }
        FIFOCache fifo(capacity);
        LRUCache lru(capacity);
        std::cout << "Cache = " << capacity << " | Requests = " << count << " | Type = " << type;
        if (type == "uniform" || type == "locality") std::cout << " | Seed = 42";
        std::cout << '\n';
        bool trace = count <= 30 && capacity <= 20;
        if (trace) std::cout << "Step  Key  FIFO (oldest first)    LRU (most recent first)\n";
        for (int i = 0; i < count; ++i) {
            bool f = fifo.access(keys[i]);
            bool l = lru.access(keys[i]);
            if (trace) {
                std::cout << i + 1 << "     " << keys[i] << "    " << (f ? "Hit  " : "Miss ");
                print_state(fifo);
                std::cout << "    " << (l ? "Hit  " : "Miss ");
                print_state(lru);
                std::cout << '\n';
            }
        }
        print_result(fifo);
        print_result(lru);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
