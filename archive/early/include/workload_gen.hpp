#pragma once
#include <random>
#include <vector>
#include <string>
#include <stdexcept>
class WorkloadGenerator {
public:
    static std::vector<int> generate(const std::string& type, size_t n, unsigned seed=42) {
        std::mt19937 rng(seed);
        std::uniform_int_distribution<int> all(0,1999), hot(0,399), cold(400,1999);
        std::bernoulli_distribution choose_hot(0.8);
        std::vector<int> v; v.reserve(n);
        for(size_t i=0;i<n;++i) {
            if(type=="uniform") v.push_back(all(rng));
            else if(type=="locality") v.push_back(choose_hot(rng)?hot(rng):cold(rng));
            else if(type=="sequential") v.push_back(static_cast<int>(i%2000));
            else throw std::invalid_argument("Unknown workload");
        }
        return v;
    }
};
