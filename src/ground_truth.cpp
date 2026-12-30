#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <cassert>
#include "../include/fifo_cache.hpp"
#include "../include/lru_cache.hpp"

std::string format_state(const std::vector<int>& state) {
    std::string res = "[";
    for (size_t i = 0; i < state.size(); ++i) {
        res += std::to_string(state[i]);
        if (i + 1 < state.size()) res += ", ";
    }
    res += "]";
    return res;
}

void run_ground_truth_verification() {
    const size_t capacity = 3;
    const std::vector<int> sample_requests = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};

    FIFOCache fifo(capacity);
    LRUCache lru(capacity);

    std::cout << "=====================================================================================\n";
    std::cout << " KIEM THU DOI CHIEU MAU (GROUND-TRUTH VERIFICATION) - C = 3, N = 12\n";
    std::cout << "=====================================================================================\n";
    std::cout << std::left
              << std::setw(6)  << "Buoc"
              << std::setw(7)  << "Khoa"
              << std::setw(18) << "Trang thai FIFO"
              << std::setw(12) << "KQ FIFO"
              << std::setw(22) << "Trang thai LRU(MRU->LRU)"
              << std::setw(12) << "KQ LRU" << "\n";
    std::cout << "-------------------------------------------------------------------------------------\n";

    for (size_t i = 0; i < sample_requests.size(); ++i) {
        int key = sample_requests[i];
        bool fifo_hit = fifo.access(key);
        bool lru_hit = lru.access(key);

        std::cout << std::left
                  << std::setw(6)  << (i + 1)
                  << std::setw(7)  << key
                  << std::setw(18) << format_state(fifo.get_current_state())
                  << std::setw(12) << (fifo_hit ? "Hit" : "Miss")
                  << std::setw(22) << format_state(lru.get_current_state())
                  << std::setw(12) << (lru_hit ? "Hit" : "Miss") << "\n";
    }
    std::cout << "-------------------------------------------------------------------------------------\n\n";

    CacheStats fifo_stats = fifo.get_stats();
    std::vector<int> expected_fifo_state = {5, 3, 4};
    assert(fifo_stats.hits == 3);
    assert(fifo_stats.misses == 9);
    assert(fifo_stats.evictions == 6);
    assert(fifo.get_current_state() == expected_fifo_state);

    CacheStats lru_stats = lru.get_stats();
    std::vector<int> expected_lru_state = {5, 4, 3}; // Thứ tự từ MRU -> LRU là [5, 4, 3]
    assert(lru_stats.hits == 2);
    assert(lru_stats.misses == 10);
    assert(lru_stats.evictions == 7);
    assert(lru.get_current_state() == expected_lru_state);

    std::cout << "[TONG KET FIFO] Hit = " << fifo_stats.hits
              << " (" << std::fixed << std::setprecision(2) << fifo_stats.hit_ratio() << "%)"
              << " | Miss = " << fifo_stats.misses
              << " | Evictions = " << fifo_stats.evictions
              << " | Trang thai cuoi: " << format_state(fifo.get_current_state()) << "\n";

    std::cout << "[TONG KET LRU ] Hit = " << lru_stats.hits
              << " (" << std::fixed << std::setprecision(2) << lru_stats.hit_ratio() << "%)"
              << " | Miss = " << lru_stats.misses
              << " | Evictions = " << lru_stats.evictions
              << " | Trang thai cuoi (MRU->LRU): " << format_state(lru.get_current_state()) << "\n\n";

    std::cout << ">>> KET LUAN: TAT CA CAC TEST DOI CHIEU CHINH XAC 100% (PASSED)!\n";
}

int main() {
    run_ground_truth_verification();
    return 0;
}