// Copyright (c) 2026 The Rincoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_UTIL_SYNCPERF_H
#define BITCOIN_UTIL_SYNCPERF_H

// Sync and reindex timing instrumentation: the SYNC-PERF, REINDEX-PERF and LOADINDEX-PERF
// log lines and the counters behind them. It is compiled in only by builds configured
// with --enable-sync-perf (ENABLE_SYNC_PERF); other builds contain none of it.
//
// Larger parts are wrapped in #ifdef ENABLE_SYNC_PERF; single statements use
// SYNC_PERF(statement), which expands to nothing in other builds.

#if defined(HAVE_CONFIG_H)
#include <config/bitcoin-config.h>
#endif

#ifdef ENABLE_SYNC_PERF
#define SYNC_PERF(...) __VA_ARGS__
#else
#define SYNC_PERF(...)
#endif

#endif // BITCOIN_UTIL_SYNCPERF_H
