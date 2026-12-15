// Copyright (c) 2026 The Rincoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <util/parallel_for.h>

#include <test/util/setup_common.h>

#include <boost/test/unit_test.hpp>

#include <atomic>
#include <stdexcept>
#include <vector>

BOOST_FIXTURE_TEST_SUITE(parallel_for_tests, BasicTestingSetup)

BOOST_AUTO_TEST_CASE(every_index_runs_once)
{
    for (const size_t n : {size_t{0}, size_t{1}, size_t{3}, size_t{17}, size_t{1000}, size_t{4099}}) {
        std::vector<std::atomic<int>> runs(n);
        for (auto& r : runs) r = 0;
        ParallelFor(n, /*max_threads=*/16, /*min_per_thread=*/1, [&](size_t i) { ++runs[i]; });
        for (size_t i = 0; i < n; ++i) BOOST_CHECK_EQUAL(runs[i].load(), 1);
    }
}

BOOST_AUTO_TEST_CASE(exception_reaches_the_caller)
{
    // The throwing index lies in the caller's slice (0), in the last slice (n - 1) and in
    // a middle slice. Each time the exception must reach the caller after every thread is
    // joined, instead of terminating the process, and the indices of the other slices
    // still run.
    const size_t n = 1600;
    for (const size_t bad : {size_t{0}, n / 2, n - 1}) {
        std::vector<std::atomic<int>> runs(n);
        for (auto& r : runs) r = 0;
        BOOST_CHECK_THROW(ParallelFor(n, /*max_threads=*/16, /*min_per_thread=*/1, [&](size_t i) {
            if (i == bad) throw std::runtime_error("fn failed");
            ++runs[i];
        }), std::runtime_error);
        BOOST_CHECK_EQUAL(runs[bad].load(), 0);
        // With more than one thread, the slice after the bad one (or index 0's slice when
        // the bad index is last) is independent and must have completed.
        if (std::thread::hardware_concurrency() > 1) {
            const size_t other = bad == n - 1 ? 0 : n - 1;
            BOOST_CHECK_EQUAL(runs[other].load(), 1);
        }
    }
}

BOOST_AUTO_TEST_CASE(several_exceptions_rethrow_one)
{
    BOOST_CHECK_THROW(ParallelFor(1000, /*max_threads=*/16, /*min_per_thread=*/1, [](size_t) {
        throw std::runtime_error("every index fails");
    }), std::runtime_error);
}

BOOST_AUTO_TEST_SUITE_END()
