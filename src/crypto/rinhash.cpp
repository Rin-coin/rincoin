// Copyright (c) 2024-2025 The Rincoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#include "rinhash.h"
#include "uint256.h"
#include "serialize.h"
#include "crypto/blake3/blake3.h"
#include "crypto/sha3.h"
#include "crypto/argon2/include/argon2.h"
// From crypto/argon2/argon2_dispatch.h (not included: it needs the argon2-internal include path).
extern "C" {
void argon2_dispatch_init(void);
const char* argon2_get_impl_name(void);
int argon2_dispatch_selftest_failed(void);
}
#include <span.h> // MakeUCharSpan を使うなら必要
#include <util/syncperf.h>
#include <atomic>
#include <chrono>
#include <stdexcept>
#include <string>

#ifdef ENABLE_SYNC_PERF
static std::atomic<uint64_t> g_rinhash_calls{0};
static std::atomic<uint64_t> g_rinhash_nanos{0};

RinHashStats GetRinHashStats()
{
    return {g_rinhash_calls.load(std::memory_order_relaxed), g_rinhash_nanos.load(std::memory_order_relaxed)};
}
#endif

//! Select the Argon2 implementation (with its self-test) exactly once, before the first
//! hash, even when the first hashes are computed concurrently: a function-local static
//! is initialized thread-safely and other threads wait for it.
static void EnsureArgon2Dispatch()
{
    static const bool ready = (argon2_dispatch_init(), true);
    (void)ready;
}

std::string RinHashImplementation()
{
    EnsureArgon2Dispatch();
    std::string name = argon2_get_impl_name();
    if (argon2_dispatch_selftest_failed()) name += " (optimized implementation failed the self-test)";
    return name;
}

bool RinHashSelfTestFailed()
{
    EnsureArgon2Dispatch();
    return argon2_dispatch_selftest_failed() != 0;
}

uint256 RinHash(const CBlockHeader& block)
{
    EnsureArgon2Dispatch();
    SYNC_PERF(const auto rinhash_start = std::chrono::steady_clock::now();)
    // Fixed RinHash Argon2d parameters.
    static const std::string kSalt = "RinCoinSalt";
    constexpr uint32_t kTCost = 2;
    constexpr uint32_t kMCost = 64;
    constexpr uint32_t kLanes = 1;

    CDataStream ss(SER_GETHASH, PROTOCOL_VERSION);
    ss << block;
    std::vector<unsigned char> input(ss.begin(), ss.end());

    uint8_t blake3_out[32];
    blake3_hasher blake_hasher;
    blake3_hasher_init(&blake_hasher);
    blake3_hasher_update(&blake_hasher, input.data(), input.size());
    blake3_hasher_finalize(&blake_hasher, blake3_out, 32);

    uint8_t argon2_out[32];
    argon2_context context = {};
    context.out = argon2_out;
    context.outlen = 32;
    context.pwd = blake3_out;
    context.pwdlen = 32;
    context.salt = (uint8_t*)kSalt.data();
    context.saltlen = kSalt.size();
    context.t_cost = kTCost;
    context.m_cost = kMCost;
    context.lanes = kLanes;
    context.threads = 1;
    context.version = ARGON2_VERSION_13;
    context.allocate_cbk = nullptr;
    context.free_cbk = nullptr;
    context.flags = ARGON2_DEFAULT_FLAGS;

    if (argon2d_ctx(&context) != ARGON2_OK) {
        throw std::runtime_error("Argon2d hashing failed");
    }

    uint8_t sha3_out[32];
    SHA3_256().Write(Span<const unsigned char>(argon2_out, 32)).Finalize(sha3_out);

#ifdef ENABLE_SYNC_PERF
    g_rinhash_calls.fetch_add(1, std::memory_order_relaxed);
    g_rinhash_nanos.fetch_add(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - rinhash_start).count(), std::memory_order_relaxed);
#endif
    return uint256(std::vector<unsigned char>(sha3_out, sha3_out + 32));
}
