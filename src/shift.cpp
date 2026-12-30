#include "fifo_cache.hpp"
#include "lru_cache.hpp"
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

constexpr int block = 1000, midpoint = 500000, total = 1000000;
void run(ICachePolicy& cache, int capacity, const std::vector<int>& keys,
         unsigned seed, bool shift, std::ostream& csv) {
    CacheStats previous;
    for (int i = 0; i < total; ++i) {
        cache.access(keys[i]);
        if ((i + 1) % block != 0) continue;
        const auto s = cache.get_stats();
        const auto h = s.hits - previous.hits;
        const auto m = s.misses - previous.misses;
        const auto e = s.evictions - previous.evictions;
        if (h + m != block || e > m ||
            s.evictions != s.misses - std::min<std::size_t>(capacity,s.misses))
            throw std::runtime_error("Counter validation failed");
        csv << (shift ? "shift" : "fixed") << ',' << seed << ',' << capacity
            << ',' << cache.name() << ',' << i+1-midpoint << ','
            << h << ',' << m << ',' << e << '\n';
        previous = s;
    }
}

int main() {
    std::ofstream csv("windows.csv");
    csv.exceptions(std::ios::failbit | std::ios::badbit);
    csv << "scenario,seed,capacity,policy,end_offset,hits,misses,evictions\n";
    std::cout << "CACHE EXPERIMENT - FIFO / LRU\n"
              << "N=1000000 | K=2000 | window=1000 | change at 500000\n";
    int runs = 0;
    for (unsigned seed : {42u,43u,44u}) {
        std::mt19937 rng(seed);
        std::bernoulli_distribution hot(0.80);
        std::uniform_int_distribution<int> hot_key(0,399), cold_key(400,1999);
        std::vector<int> fixed, changed;
        fixed.reserve(total);
        changed.reserve(total);
        for (int i = 0; i < total; ++i) {
            int key = hot(rng) ? hot_key(rng) : cold_key(rng);
            fixed.push_back(key);
            // Swap the two 400-key groups after the change point.
            if (i >= midpoint && key < 800) key = (key + 400) % 800;
            changed.push_back(key);
        }
        for (int capacity : {100,500}) {
            for (bool shift : {false,true}) {
                FIFOCache fifo(capacity);
                LRUCache lru(capacity);
                const auto& keys = shift ? changed : fixed;
                run(fifo,capacity,keys,seed,shift,csv);
                run(lru,capacity,keys,seed,shift,csv);
                runs += 2;
            }
        }
        std::cout << "seed " << seed << ": 8 configurations passed\n";
    }
    csv.close();
    std::cout << runs << " simulations | " << runs*total
              << " requests | " << runs*(total/block) << " CSV rows\n";
}
