// Copyright (c) 2026 The Rincoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_UTIL_PARALLEL_FOR_H
#define BITCOIN_UTIL_PARALLEL_FOR_H

#include <algorithm>
#include <cstddef>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

/**
 * Run fn(i) for every i in [0, n), split into contiguous slices over at most
 * max_threads threads (the calling thread takes the first slice). Small inputs
 * run inline. fn must only write state owned by index i.
 *
 * If fn throws, the slice it was running stops, the other slices finish, and the
 * first exception is rethrown in the calling thread after every thread has been
 * joined. If a thread cannot be started, its slice and the remaining ones run in
 * the calling thread.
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
    std::mutex error_mutex;
    std::exception_ptr error;
    const auto run_slice = [&fn, &error_mutex, &error](size_t begin, size_t end) {
        try {
            for (size_t i = begin; i < end; ++i) fn(i);
        } catch (...) {
            std::lock_guard<std::mutex> lock(error_mutex);
            if (!error) error = std::current_exception();
        }
    };
    std::vector<std::thread> workers;
    workers.reserve(threads - 1);
    size_t first_inline = threads; // slices from this one on run in the calling thread
    for (size_t t = 1; t < threads; ++t) {
        const size_t begin = t * chunk;
        if (begin >= n) break;
        try {
            workers.emplace_back(run_slice, begin, std::min(n, begin + chunk));
        } catch (...) {
            first_inline = t;
            break;
        }
    }
    run_slice(0, std::min(n, chunk));
    for (size_t t = first_inline; t < threads; ++t) {
        const size_t begin = t * chunk;
        if (begin >= n) break;
        run_slice(begin, std::min(n, begin + chunk));
    }
    for (auto& w : workers) w.join();
    if (error) std::rethrow_exception(error);
}

#endif // BITCOIN_UTIL_PARALLEL_FOR_H
