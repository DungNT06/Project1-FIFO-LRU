#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>
#include "fifo_cache.hpp"
#include "lru_cache.hpp"

constexpr int N=1000000, K=2000;
struct Cache {
    std::array<int,K> prev{}, next{};
    std::array<bool,K> present{};
    int head=-1, tail=-1, size=0, capacity;
    bool lru;
    Cache(int c,bool l):capacity(c),lru(l){}
    void detach(int k) {
        if(prev[k]>=0) next[prev[k]]=next[k]; else head=next[k];
        if(next[k]>=0) prev[next[k]]=prev[k]; else tail=prev[k];
    }
    bool access(int k) {
        bool hit=present[k];
        if(hit) {
            if(!lru || k==tail) return true;
            detach(k);
        } else {
            if(size==capacity) {
                present[head]=false;
                detach(head);
            } else ++size;
            present[k]=true;
        }
        prev[k]=tail;
        next[k]=-1;
        if(tail>=0) next[tail]=k; else head=k;
        tail=k;
        return hit;
    }
};
struct Result {
    std::vector<int> hits;
    int total=0;
};
Result simulate(const std::vector<int>& keys,int c,bool lru,bool verify) {
    Cache cache(c,lru);
    FIFOCache fifo(c);
    LRUCache recent(c);
    ICachePolicy& reference=lru ? static_cast<ICachePolicy&>(recent) : fifo;
    Result r;
    r.hits.resize(N/100);
    for(int i=0;i<N;++i) {
        bool hit=cache.access(keys[i]);
        if(verify && hit!=reference.access(keys[i])) throw std::runtime_error("Mismatch");
        r.hits[i/100]+=hit;
        r.total+=hit;
    }
    return r;
}
int main() {
    std::ofstream out("runs.csv"), events("events.csv");
    out.exceptions(std::ios::failbit|std::ios::badbit);
    events.exceptions(std::ios::failbit|std::ios::badbit);
    out<<"seed,prob,overlap,period,capacity,policy,hits,misses,evictions,changes,recovered,first_hits,extra_misses\n";
    events<<"seed,prob,overlap,period,capacity,policy,change,first_hits,ref_hits,recovery,rec90,rec99\n";
    int count=0;
    for(int seed=42;seed<52;++seed) {
        for(int prob:{20,50,80,95}) {
            std::mt19937 rng(seed);
            std::bernoulli_distribution hot(prob/100.0);
            std::uniform_int_distribution<int> a(0,399),b(400,1999);
            std::vector<int> base(N),keys(N);
            for(int& k:base) k=hot(rng)?a(rng):b(rng);
            for(int c:{50,100,200,400,500,1000,2000}) {
                if(prob!=80 && c!=100 && c!=500) continue;
                for(bool lru:{false,true}) {
                    Result reference;
                    for(int period:{0,500000,100000,10000,5000,2000,1000,500}) {
                        for(int overlap:{0,25,50,75}) {
                            if(overlap && (prob!=80 || (c!=100 && c!=500) ||
                               (period!=1000 && period!=10000))) continue;
                            if(prob!=80 && period!=0 && period!=1000 && period!=10000) continue;
                            int shift=400-4*overlap;
                            for(int i=0;i<N;++i) {
                                int k=base[i];
                                if(period && (i/period)%2 && k<400+shift)
                                    k=(k+shift)%(400+shift);
                                keys[i]=k;
                            }
                            auto r=simulate(keys,c,lru,seed==42 && prob==80 && overlap==0 &&
                                           (c==100 || c==500) && (period==0 || period==500000));
                            if(!period) reference=r;
                            int changes=0, recovered=0, first=0;
                            auto id=std::to_string(seed)+","+std::to_string(prob)+","+
                                std::to_string(overlap)+","+std::to_string(period)+","+
                                std::to_string(c)+","+(lru?"LRU":"FIFO");
                            for(int start=period;period && start<N;start+=period) {
                                ++changes;
                                int i=start/100, end=(start+period)/100;
                                int f=0, ref=0;
                                for(int j=i;j<i+std::min(10,period/100);++j) {
                                    f+=r.hits[j];
                                    ref+=reference.hits[j];
                                }
                                first+=f;
                                auto time_to_recover=[&](int threshold) {
                                    int streak=0;
                                    for(int j=i;j<end;++j) {
                                        if(100*r.hits[j]>=threshold*reference.hits[j]) ++streak;
                                        else streak=0;
                                        if(streak==3) return (j-i+1)*100;
                                    }
                                    return -1;
                                };
                                int recovery=time_to_recover(95);
                                if(recovery>0) ++recovered;
                                events<<id<<','<<start<<','<<f<<','<<ref<<','<<recovery<<','<<time_to_recover(90)<<','<<time_to_recover(99)<<'\n';
                            }
                            int misses=N-r.total;
                            out<<id<<','<<r.total<<','<<misses<<','<<std::max(0,misses-c)
                               <<','<<changes<<','<<recovered<<','<<first<<','<<reference.total-r.total<<'\n';
                            ++count;
                        }
                    }
                }
            }
        }
        std::cout<<"Seed "<<seed<<" completed. Total runs: "<<count<<std::endl;
    }
    out.close();
    events.close();
    std::cout<<"Verified against week 6: 8 million individual accesses.\n";
}
