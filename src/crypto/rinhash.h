// Copyright (c) 2024-2025 The Rincoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#ifndef RINHASH_H
#define RINHASH_H

#include "uint256.h"
#include <string>
#include "primitives/block.h"

//! Compute RinHash (BLAKE3 -> Argon2d -> SHA3-256) for a block header using the
//! network's fixed Argon2d parameters (t_cost=2, m_cost=64, lanes=1,
//! salt="RinCoinSalt").
uint256 RinHash(const CBlockHeader& block);

//! Name of the Argon2 implementation RinHash uses on this CPU (after its self-test).
std::string RinHashImplementation();

//! True when the optimized Argon2 implementation chosen for this CPU gave a wrong result
//! in its self-test, so RinHash uses the reference implementation.
bool RinHashSelfTestFailed();

//! Process-wide RinHash call statistics (relaxed atomics). Defined only in builds
//! configured with --enable-sync-perf (see util/syncperf.h).
struct RinHashStats {
    uint64_t calls;
    uint64_t nanos;
};
RinHashStats GetRinHashStats();

#endif // RINHASH_H
