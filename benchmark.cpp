#include "structures.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
using Clock=std::chrono::steady_clock;
volatile long long checksum=0;

// Median of seven batches. Include heap construction in every top-five query.
template<class Work> double median(int repeats,Work work) {
    std::vector<double> times;
    for (int trial=0;trial<7;++trial) {
        auto begin=Clock::now();
        for (int i=0;i<repeats;++i) checksum+=work(i);
        auto ns=std::chrono::duration<double,std::nano>(Clock::now()-begin).count();
        times.push_back(ns/repeats);
    }
    std::sort(times.begin(),times.end()); return times[3];
}
int main() {
    std::cout<<"records,linear_ns,hash_ns,bst_ns,merge_top5_us,heap_top5_us\n"<<std::fixed<<std::setprecision(2);
    for (int n:{100,500,1000,5000,10000}) {
        std::mt19937 rng(208);
        std::vector<int> ids(n); std::iota(ids.begin(),ids.end(),1); std::shuffle(ids.begin(),ids.end(),rng);
        IdTable<int> table; NameTree tree; std::vector<std::string> keys(n+1);
        std::vector<Rank> ranks;
        for (int id:ids) {
            table.put(id,id); keys[id]="Item "+std::to_string(id); tree.insert(keys[id],id);
            ranks.emplace_back(rng()%1000,-id);
        }
        std::vector<int> queries; for (int i=0;i<4096;++i) queries.push_back(1+rng()%n);
        auto linear=median(4096,[&](int i){return *std::find(ids.begin(),ids.end(),queries[i]);});
        auto hash=median(4096,[&](int i){return *table.find(queries[i]);});
        auto bst=median(4096,[&](int i){return tree.ordered(&keys[queries[i]]).front();});
        auto sorted=median(15,[&](int){auto copy=ranks; mergeSort(copy,std::greater<Rank>{});
            long long sum=0; for (int j=0;j<5;++j) sum+=copy[j].second; return sum;});
        auto heap=median(15,[&](int){MaxHeap h(ranks); long long sum=0;
            for (int j=0;j<5;++j) sum+=h.pop().second; return sum;});
        std::cout<<n<<','<<linear<<','<<hash<<','<<bst<<','<<sorted/1000<<','<<heap/1000<<'\n';
    }
}
