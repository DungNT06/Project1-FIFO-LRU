#include "../include/workload_gen.hpp"
#include "fifo_cache.hpp"
#include "lru_cache.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <cassert>
#include <algorithm>
#include <set>
int main(){
    std::filesystem::create_directories("data");
    std::filesystem::create_directories("results");
    std::ofstream out("results/layer1_results.csv"), summary("results/workload_summary.csv");
    if(!out || !summary) return 1;
    out << "workload,N,capacity,policy,hits,misses,hit_ratio,miss_ratio\n" << std::fixed << std::setprecision(6);
    summary << "workload,N,unique_keys,hot_requests,hot_ratio\n" << std::fixed << std::setprecision(6);
    int runs=0;
    for(std::string type:{"uniform","locality","sequential"}) for(size_t n:{10000,100000,1000000}) {
        auto v=WorkloadGenerator::generate(type,n);
        assert(v.size()==n && v==WorkloadGenerator::generate(type,n));
        std::ofstream data("data/"+type+"_"+std::to_string(n)+".txt");
        if(!data) return 1;
        size_t hot=0; std::set<int> keys;
        for(size_t i=0;i<n;++i){ int k=v[i]; assert(k>=0 && k<2000); if(type=="sequential") assert(k==int(i%2000)); hot+=(k<400); keys.insert(k); data<<k<<'\n'; }
        data.close(); if(!data) return 1;
        double ratio=100.0*hot/n;
        if(type=="locality") assert(ratio>78 && ratio<82);
        summary<<type<<','<<n<<','<<keys.size()<<','<<hot<<','<<ratio<<'\n';
        for(size_t c:{10,50,100,500}){
            FIFOCache fifo(c); LRUCache lru(c);
            for(ICachePolicy* p:{static_cast<ICachePolicy*>(&fifo),static_cast<ICachePolicy*>(&lru)}){
                for(int k:v) p->access(k);
                auto s=p->get_stats(); assert(s.total_requests==n && s.hits+s.misses==n);
                if(type=="sequential") assert(s.hits==0);
                out<<type<<','<<n<<','<<c<<','<<p->name()<<','<<s.hits<<','<<s.misses<<','<<s.hit_ratio()<<','<<s.miss_ratio()<<'\n';
                ++runs;
            }
        }
        std::cout<<type<<" N="<<n<<" hot="<<ratio<<"% OK\n";
    }
    assert(runs==72); std::cout<<"PASS: "<<runs<<" simulations\n";
}
