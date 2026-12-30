#include "../include/workload_gen.hpp"
#include "../include/fifo_cache.hpp"
#include "../include/lru_cache.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <set>
#include <stdexcept>
#include <cmath>

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

struct WorkloadStats { std::size_t unique, hot; };

WorkloadStats validate_and_save(const std::string& type, std::size_t n,
                                const std::vector<int>& v) {
    require(v.size() == n, "Wrong workload size");
    require(v == WorkloadGenerator::generate(type, n), "Not reproducible");
    std::ofstream file("data/" + type + "_" + std::to_string(n) + ".txt");
    require(bool(file), "Cannot open workload file");
    std::set<int> keys;
    std::size_t hot = 0;
    for (std::size_t i = 0; i < n; ++i) {
        int k = v[i];
        require(k >= 0 && k < WorkloadGenerator::K, "Key out of range");
        if (type == "sequential")
            require(k == int(i % WorkloadGenerator::K), "Wrong sequential order");
        hot += (k < WorkloadGenerator::HOT);
        keys.insert(k);
        file << k << '\n';
    }
    file.close(); require(bool(file), "Cannot save workload");
    double ratio = 100.0 * hot / n;
    if (type == "locality") require(std::abs(ratio - 80) < 2, "Locality out of tolerance");
    if (type == "uniform") require(std::abs(ratio - 20) < 2, "Uniform out of tolerance");
    if (type == "sequential") require(ratio == 20, "Wrong sequential hot ratio");
    return {keys.size(), hot};
}

CacheStats simulate(ICachePolicy& cache, const std::vector<int>& workload) {
    cache.reset();
    for (int key : workload) cache.access(key);
    auto s = cache.get_stats();
    require(s.total_requests == workload.size(), "Wrong total requests");
    require(s.hits + s.misses == workload.size(), "Hit + Miss != N");
    require(std::abs(s.hit_ratio() + s.miss_ratio() - 100.0) < 1e-8, "Wrong ratios");
    return s;
}

int main() {
    try {
        std::filesystem::create_directories("data");
        std::filesystem::create_directories("results");
        std::ofstream out("results/layer1_results.csv"), summary("results/workload_summary.csv");
        require(bool(out) && bool(summary), "Cannot open results");
        out << "workload,N,capacity,policy,hits,misses,hit_ratio,miss_ratio\n" << std::fixed << std::setprecision(6);
        summary << "workload,N,unique_keys,hot_requests,hot_ratio\n" << std::fixed << std::setprecision(6);
        int runs = 0;
        std::size_t requests = 0;
        for (std::string type : {"uniform", "locality", "sequential"}) {
            for (std::size_t n : {10000, 100000, 1000000}) {
                auto v = WorkloadGenerator::generate(type, n);
                auto w = validate_and_save(type, n, v);
                double ratio = 100.0 * w.hot / n;
                summary << type << ',' << n << ',' << w.unique << ',' << w.hot << ',' << ratio << '\n';
                for (std::size_t c : {10, 50, 100, 500}) {
                    FIFOCache fifo(c); LRUCache lru(c);
                    for (ICachePolicy* p : {static_cast<ICachePolicy*>(&fifo), static_cast<ICachePolicy*>(&lru)}) {
                        auto s = simulate(*p, v);
                        if (type == "sequential") require(s.hits == 0, "Sequential hit must be zero");
                        out << type << ',' << n << ',' << c << ',' << p->name() << ',' << s.hits << ',' << s.misses << ',' << s.hit_ratio() << ',' << s.miss_ratio() << '\n';
                        ++runs; requests += n;
                    }
                }
                std::cout << type << " N=" << n << " hot=" << ratio << "% OK\n";
            }
        }
        out.close(); summary.close();
        require(bool(out) && bool(summary), "Cannot write results");
        require(runs == 72 && requests == 26640000, "Wrong scenario count");
        std::cout << "PASS: " << runs << " simulations\nTotal requests: " << requests << '\n';
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << '\n';
        return 1;
    }
}
