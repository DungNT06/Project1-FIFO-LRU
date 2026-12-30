#include "fifo_cache.hpp"
#include "lru_cache.hpp"
#include "workload_gen.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>

using Clock = std::chrono::steady_clock;

void measure(ICachePolicy& cache, const std::vector<int>& keys, std::ostream& out,
             const std::string& workload, unsigned seed, int repeat) {
    cache.reset();
    const auto start = Clock::now();
    for (int key : keys) cache.access(key);
    const auto stop = Clock::now();
    const auto s = cache.get_stats();
    if (s.hits + s.misses != keys.size() ||
        s.evictions != s.misses - std::min(s.capacity, s.misses) ||
        (workload == "sequential" && s.hits != 0))
        throw std::runtime_error("Invalid counters");
    out << workload << ',' << keys.size() << ',' << s.capacity << ',' << cache.name()
        << ',' << seed << ',' << repeat << ',' << s.hits << ',' << s.misses << ','
        << s.evictions << ',' << s.hit_ratio() << ',' << s.miss_ratio() << ','
        << std::chrono::duration<double, std::milli>(stop-start).count() << '\n';
}

int main() {
    std::filesystem::create_directories("results");
    std::ofstream out("results/results.csv"), trace("results/belady.csv");
    out.exceptions(std::ios::badbit | std::ios::failbit);
    trace.exceptions(std::ios::badbit | std::ios::failbit);
    out << std::fixed << std::setprecision(6)
        << "workload,N,capacity,policy,seed,repeat,hits,misses,evictions,hit_pct,miss_pct,time_ms\n";
    for (std::string type : {"uniform","locality","sequential"}) {
        for (unsigned seed : {42u,43u,44u}) {
            if (type == "sequential" && seed != 42) continue;
            for (int n : {10000,100000,1000000}) {
                auto keys = WorkloadGenerator::generate(type,n,seed);
                for (int capacity : {10,50,100,500}) {
                    for (int r = 1; r <= 5; ++r) {
                        FIFOCache fifo(capacity);
                        LRUCache lru(capacity);
                        if (r % 2 == 1) measure(fifo,keys,out,type,seed,r);
                        measure(lru,keys,out,type,seed,r);
                        if (r % 2 == 0) measure(fifo,keys,out,type,seed,r);
                    }
                }
            }
        }
    }
    trace << "policy,capacity,step,key,hit,cumulative_misses\n";
    for (int c : {3,4}) {
        FIFOCache fifo(c);
        LRUCache lru(c);
        for (ICachePolicy* policy : std::vector<ICachePolicy*>{&fifo,&lru}) {
            int step = 0;
            for (int key : {1,2,3,4,1,2,5,1,2,3,4,5}) {
                bool hit = policy->access(key);
                trace << policy->name() << ',' << c << ',' << ++step << ',' << key
                      << ',' << hit << ',' << policy->get_stats().misses << '\n';
            }
        }
    }
    out.close();
    trace.close();
    std::cout << "Benchmark complete\n";
}
