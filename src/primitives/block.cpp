// Copyright (c) 2009-2010 Satoshi Nakamoto
// Copyright (c) 2009-2019 The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <primitives/block.h>

#include <hash.h>
#include <tinyformat.h>
#include <util/strencodings.h>
#include <crypto/common.h>
#include "crypto/rinhash.h"
#include <util/syncperf.h>
#include <streams.h>
#include <version.h>

#include <array>
#include <atomic>
#include <cstring>
#include <mutex>

namespace {

/**
 * Memoization of RinHash for block headers.
 *
 * The block hash and the PoW hash of a Rincoin header are the same memory-hard RinHash
 * (~0.1-0.2 ms each), and the same header is hashed many times while a block travels
 * through the node (network receive, CheckBlock, AcceptBlockHeader, ActivateBestChain,
 * validation callbacks, ...).
 *
 * Safety: this is a pure cache of a deterministic function. The key is the complete
 * 80-byte serialization that RinHash itself hashes, compared byte for byte on every hit,
 * and a value is only ever stored right after RinHash computed it from exactly that key.
 * Nothing from the network, the disk or the block index is ever inserted. A colliding
 * slot simply evicts; the worst an adversary can achieve is a recomputation.
 */
constexpr size_t HEADER_SIZE = 80;
constexpr size_t SHARD_COUNT = 64;      // power of two
constexpr size_t SLOTS_PER_SHARD = 1024; // power of two; 64 Ki entries, ~7.5 MiB

struct CacheSlot {
    bool used{false};
    unsigned char key[HEADER_SIZE];
    uint256 hash;
};

struct CacheShard {
    std::mutex mutex;
    std::array<CacheSlot, SLOTS_PER_SHARD> slots;
};

CacheShard* Shards()
{
    // Never destroyed: avoids destruction-order problems with threads that hash late.
    static CacheShard* shards = new CacheShard[SHARD_COUNT];
    return shards;
}

#ifdef ENABLE_SYNC_PERF
std::atomic<uint64_t> g_cache_hits{0};
std::atomic<uint64_t> g_cache_misses{0};
#endif

uint64_t ReadLE64Bytes(const unsigned char* p)
{
    uint64_t v;
    std::memcpy(&v, p, 8);
    return v;
}

uint256 CachedRinHash(const CBlockHeader& header)
{
    CDataStream ss(SER_GETHASH, PROTOCOL_VERSION);
    ss << header;
    if (ss.size() != HEADER_SIZE) return RinHash(header); // never expected; do not cache
    const unsigned char* key = reinterpret_cast<const unsigned char*>(ss.data());

    // Slot choice only; correctness never depends on it (full key comparison below).
    uint64_t mix = 0;
    for (size_t off = 0; off < HEADER_SIZE; off += 8) {
        mix = (mix ^ ReadLE64Bytes(key + off)) * 0x9E3779B97F4A7C15ULL;
        mix ^= mix >> 32;
    }
    CacheShard& shard = Shards()[mix & (SHARD_COUNT - 1)];
    CacheSlot& slot = shard.slots[(mix >> 6) & (SLOTS_PER_SHARD - 1)];

    {
        std::lock_guard<std::mutex> lock(shard.mutex);
        if (slot.used && std::memcmp(slot.key, key, HEADER_SIZE) == 0) {
            SYNC_PERF(g_cache_hits.fetch_add(1, std::memory_order_relaxed);)
            return slot.hash;
        }
    }

    SYNC_PERF(g_cache_misses.fetch_add(1, std::memory_order_relaxed);)
    const uint256 hash = RinHash(header);

    {
        std::lock_guard<std::mutex> lock(shard.mutex);
        std::memcpy(slot.key, key, HEADER_SIZE);
        slot.hash = hash;
        slot.used = true;
    }
    return hash;
}

} // namespace

#ifdef ENABLE_SYNC_PERF
BlockHashCacheStats GetBlockHashCacheStats()
{
    return {g_cache_hits.load(std::memory_order_relaxed), g_cache_misses.load(std::memory_order_relaxed)};
}
#endif

uint256 CBlockHeader::GetHash() const
{
    return CachedRinHash(*this);
}

uint256 CBlockHeader::GetPoWHash() const
{
    // Same function as GetHash() for Rincoin; shares the cache.
    return CachedRinHash(*this);
}

std::string CBlock::ToString() const
{
    std::stringstream s;
    s << strprintf("CBlock(hash=%s, ver=0x%08x, hashPrevBlock=%s, hashMerkleRoot=%s, nTime=%u, nBits=%08x, nNonce=%u, vtx=%u)\n",
        GetHash().ToString(),
        nVersion,
        hashPrevBlock.ToString(),
        hashMerkleRoot.ToString(),
        nTime, nBits, nNonce,
        vtx.size());
    for (const auto& tx : vtx) {
        s << "  " << tx->ToString() << "\n";
    }
    return s.str();
}

CTransactionRef CBlock::GetHogEx() const noexcept
{
    if (vtx.size() >= 2 && vtx.back()->IsHogEx()) {
        assert(!vtx.back()->vout.empty());
        return vtx.back();
    }

    return nullptr;
}