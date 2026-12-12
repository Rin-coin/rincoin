// Copyright (c) 2026 The Rincoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_UTIL_PARALLEL_FOR_H
#define BITCOIN_UTIL_PARALLEL_FOR_H

#include <algorithm>
#include <cstddef>
#include <thread>
#include <vector>

/**
 * Run fn(i) for every i in [0, n), split into contiguous slices over at most
 * max_threads threads (the calling thread takes the first slice). Small inputs
 * run inline. fn must only write state owned by index i.
 */
template <typename Fn>
void ParallelFor(size_t n, unsigned int max_threads, size_t min_per_thread, Fn&& fn)
{
    if (n == 0) return;
    const unsigned int hw = std::max(1u, std::thread::hardware_concurrency());
    size_t threads = std::min<size_t>({(size_t)hw, (size_t)std::max(1u, max_threads), std::max<size_t>(1, n / std::max<size_t>(1, min_per_thread))});
    if (threads <= 1) {
        for (size_t i = 0; i < n; ++i) fn(i);
        return;
    }
    const size_t chunk = (n + threads - 1) / threads;
    std::vector<std::thread> workers;
    workers.reserve(threads - 1);
    for (size_t t = 1; t < threads; ++t) {
        const size_t begin = t * chunk;
        const size_t end = std::min(n, begin + chunk);
        if (begin >= end) break;
        workers.emplace_back([&fn, begin, end] { for (size_t i = begin; i < end; ++i) fn(i); });
    }
    for (size_t i = 0; i < std::min(n, chunk); ++i) fn(i);
    for (auto& w : workers) w.join();
}

#endif // BITCOIN_UTIL_PARALLEL_FOR_H
