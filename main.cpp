#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <thread>
#include <vector>

using Clock = std::chrono::steady_clock;
using Value = std::uint64_t;

Value workload(size_t i) {
    Value v = i+1;
    for (size_t j=0; j<1000+(i%23)*500; ++j)
        v = (v ^ (v >> 13)) * 6364136223846793005ULL + 1;
    return v;
}

std::vector<Value> schedule(size_t n, unsigned workers, bool adaptive) {
    std::vector<Value> result(n);
    std::atomic<size_t> next{0};
    std::vector<std::jthread> pool;
    for (unsigned id=0; id<workers; ++id) {
        pool.emplace_back([&,id] {
            if (!adaptive) {
                for (size_t i=n*id/workers; i<n*(id+1)/workers; ++i)
                    result[i]=workload(i);
                return;
            }
            // Shrink each reservation as the unclaimed tail gets shorter.
            for (;;) {
                size_t pos=next.load(std::memory_order_relaxed);
                if (pos>=n) break;
                size_t chunk=std::max<size_t>(1,(n-pos)/(workers*4));
                size_t begin=next.fetch_add(chunk,std::memory_order_relaxed);
                for (size_t i=begin; i<std::min(n,begin+chunk); ++i)
                    result[i]=workload(i);
            }
        });
    }
    pool.clear(); // Join before moving the result vector.
    return result;
}

int main() {
    unsigned workers=std::clamp(std::thread::hardware_concurrency(),1u,8u);
    for (size_t n : {0,1,7,103,8192}) {
        std::vector<Value> reference(n);
        for (size_t i=0;i<n;++i) reference[i]=workload(i);
        for (bool adaptive : {false,true}) {
            std::vector<double> times;
            for (int run=0;run<11;++run) {
                auto start=Clock::now();
                auto output=schedule(n,workers,adaptive);
                auto elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start);
                if (output!=reference) return 1;
                if (run) times.push_back(elapsed.count());
            }
            std::sort(times.begin(),times.end());
            std::cout << (adaptive?"adaptive":"static") << " n=" << n
                      << " workers=" << workers << " median_ms=" << (times[4]+times[5])/2
                      << " max_ms=" << times.back() << '\n';
        }
    }
}
