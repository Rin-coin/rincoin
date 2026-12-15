// Copyright (c) 2026 The Rincoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
//
// The shortcuts that take a header's hash from the block index instead of computing
// RinHash (HeaderMatchesIndex, PrecomputeHeaderHashes) and the proof-of-work check that
// makes them safe when the block index is loaded.

#include <arith_uint256.h>
#include <chain.h>
#include <chainparams.h>
#include <pow.h>
#include <primitives/block.h>
#include <test/util/setup_common.h>
#include <txdb.h>
#include <uint256.h>
#include <validation.h>

#include <boost/test/unit_test.hpp>

#include <map>
#include <memory>
#include <vector>

BOOST_FIXTURE_TEST_SUITE(header_shortcut_tests, TestingSetup)

static CBlockIndex* Genesis()
{
    LOCK(cs_main);
    return ::ChainActive().Genesis();
}

BOOST_AUTO_TEST_CASE(header_matches_index_needs_all_six_fields)
{
    const CBlockIndex* genesis = Genesis();
    BOOST_REQUIRE(genesis);
    const CBlockHeader header = genesis->GetBlockHeader();
    BOOST_CHECK(HeaderMatchesIndex(header, *genesis));

    // Any single field changed: no match.
    for (int field = 0; field < 6; ++field) {
        CBlockHeader h = header;
        switch (field) {
        case 0: h.nVersion ^= 1; break;
        case 1: h.hashPrevBlock = uint256S("01"); break;
        case 2: h.hashMerkleRoot = uint256S("01"); break;
        case 3: h.nTime ^= 1; break;
        case 4: h.nBits ^= 1; break;
        case 5: h.nNonce ^= 1; break;
        }
        BOOST_CHECK(!HeaderMatchesIndex(h, *genesis));
    }

    // An entry that failed validation still holds its header and still matches.
    CBlockIndex failed = *genesis;
    failed.nStatus |= BLOCK_FAILED_VALID;
    BOOST_CHECK(HeaderMatchesIndex(header, failed));
}

BOOST_AUTO_TEST_CASE(precompute_uses_the_index_only_for_identical_headers)
{
    const CBlockIndex* genesis = Genesis();
    BOOST_REQUIRE(genesis);
    CBlockHeader child;
    child.hashPrevBlock = genesis->GetBlockHash();
    child.nTime = genesis->nTime + 1;
    child.nBits = genesis->nBits;

    std::vector<uint256> hashes, pow_hashes;

    // The real genesis header: its hash comes from the index and equals RinHash.
    PrecomputeHeaderHashes({genesis->GetBlockHeader(), child}, hashes, pow_hashes);
    BOOST_CHECK(hashes[0] == genesis->GetBlockHash());
    BOOST_CHECK(hashes[0] == genesis->GetBlockHeader().GetHash());
    BOOST_CHECK(hashes[1] == child.GetHash());
    BOOST_CHECK(pow_hashes == hashes);

    // A forged header that claims to be genesis (the next header points at the genesis
    // hash) but differs in one field gets its own hash, not the genesis hash.
    CBlockHeader forged = genesis->GetBlockHeader();
    forged.nNonce ^= 1;
    PrecomputeHeaderHashes({forged, child}, hashes, pow_hashes);
    BOOST_CHECK(hashes[0] == forged.GetHash());
    BOOST_CHECK(hashes[0] != genesis->GetBlockHash());
}

BOOST_AUTO_TEST_CASE(precompute_ignores_empty_parent_entries)
{
    // A damaged block index lacks the record of a parent, so LoadBlockIndex created an
    // empty entry for its hash. A peer sends an all-zero header followed by a header that
    // points at that hash. The all-zero header must be hashed (and so fail its proof of
    // work later), not take the hash of the empty entry.
    const uint256 missing_parent = InsecureRand256();
    {
        LOCK(cs_main);
        CBlockIndex* entry = new CBlockIndex(); // the block index map owns it
        auto it = g_chainman.BlockIndex().emplace(missing_parent, entry).first;
        entry->phashBlock = &it->first;
    }
    CBlockHeader child;
    child.hashPrevBlock = missing_parent;

    std::vector<uint256> hashes, pow_hashes;
    PrecomputeHeaderHashes({CBlockHeader(), child}, hashes, pow_hashes);
    BOOST_CHECK(hashes[0] == CBlockHeader().GetHash());
    BOOST_CHECK(hashes[0] != missing_parent);
}

BOOST_AUTO_TEST_CASE(index_load_rejects_an_entry_without_valid_proof_of_work)
{
    const auto regtest = CreateChainParams(*m_node.args, CBaseChainParams::REGTEST);
    const Consensus::Params& consensus = regtest->GetConsensus();

    std::vector<uint256> hashes;
    hashes.reserve(2); // entries point into it
    std::vector<std::unique_ptr<CBlockIndex>> entries;
    for (int i = 0; i < 2; ++i) {
        hashes.push_back(InsecureRand256());
        auto entry = std::make_unique<CBlockIndex>();
        entry->phashBlock = &hashes.back();
        entry->nHeight = 1 + i;
        entry->nBits = UintToArith256(consensus.powLimit).GetCompact();
        entry->nNonce = i * 1000000;
        entry->nStatus = BLOCK_VALID_TREE;
        entry->pprev = entries.empty() ? nullptr : entries.back().get();
        // Entry 0 has a valid proof of work; entry 1 is changed until it has none, as
        // damage to the database (or a tampered one) would leave it.
        const bool want_valid = i == 0;
        while (CheckProofOfWork(entry->GetBlockHeader().GetPoWHash(), entry->nBits, consensus) != want_valid) ++entry->nNonce;
        entries.push_back(std::move(entry));
    }

    const auto load = [&](std::vector<const CBlockIndex*> blocks) {
        CBlockTreeDB db(1 << 20, /* fMemory */ true, /* fWipe */ true);
        BOOST_REQUIRE(db.WriteBatchSync({}, 0, blocks));
        std::map<uint256, std::unique_ptr<CBlockIndex>> loaded;
        std::vector<CBlockIndex*> before_s6b_rules;
        return db.LoadBlockIndexGuts(consensus, [&](const uint256& hash) -> CBlockIndex* {
            if (hash.IsNull()) return nullptr;
            auto& slot = loaded[hash];
            if (!slot) slot = std::make_unique<CBlockIndex>();
            return slot.get();
        }, before_s6b_rules);
    };
    BOOST_CHECK(load({entries[0].get()}));
    BOOST_CHECK(!load({entries[0].get(), entries[1].get()}));
}

BOOST_AUTO_TEST_SUITE_END()
