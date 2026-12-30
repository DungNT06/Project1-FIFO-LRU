#pragma once
#include <cstddef>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

class WorkloadGenerator {
public:
    static constexpr int K = 2000;
    static constexpr int HOT = K / 5;
    static constexpr unsigned SEED = 42;

    // Moi khoa co xac suat 1/K.
    static std::vector<int> uniform(std::size_t n, unsigned seed = SEED) {
        std::mt19937 rng(seed);
        std::uniform_int_distribution<int> all(0, K - 1);
        std::vector<int> v; v.reserve(n);
        for (std::size_t i = 0; i < n; ++i) v.push_back(all(rng));
        return v;
    }

    // Chon nhom theo Bernoulli, sau do chon deu trong nhom.
    static std::vector<int> locality(std::size_t n, unsigned seed = SEED) {
        std::mt19937 rng(seed);
        std::bernoulli_distribution choose_hot(0.8);
        std::uniform_int_distribution<int> hot(0, HOT - 1), cold(HOT, K - 1);
        std::vector<int> v; v.reserve(n);
        for (std::size_t i = 0; i < n; ++i)
            v.push_back(choose_hot(rng) ? hot(rng) : cold(rng));
        return v;
    }

    // Quet tuan tu voi chu ky K, khong can RNG.
    static std::vector<int> sequential(std::size_t n) {
        std::vector<int> v; v.reserve(n);
        for (std::size_t i = 0; i < n; ++i) v.push_back(static_cast<int>(i % K));
        return v;
    }

    static std::vector<int> generate(const std::string& type, std::size_t n,
                                     unsigned seed = SEED) {
        if (type == "uniform") return uniform(n, seed);
        if (type == "locality") return locality(n, seed);
        if (type == "sequential") return sequential(n);
        throw std::invalid_argument("Unknown workload");
    }
};
