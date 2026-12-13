// Copyright (c) 2026 The Rincoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
//
// ProcessNewBlockHeaders checks a batch of headers in two phases. Whatever the outcome of
// the batch, every header that stays in the block index as valid must have the difficulty
// (nBits) the chain requires, and the best header must be a valid one.

#include <arith_uint256.h>
#include <chain.h>
#include <chainparams.h>
#include <consensus/merkle.h>
#include <consensus/validation.h>
#include <miner.h>
#include <pow.h>
#include <primitives/block.h>
#include <script/script.h>
#include <test/util/setup_common.h>
#include <validation.h>
#include <versionbits.h>

#include <boost/test/unit_test.hpp>

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

BOOST_FIXTURE_TEST_SUITE(header_batch_tests, RegTestingSetup)

static const CBlockIndex* Tip()
{
    LOCK(cs_main);
    return ::ChainActive().Tip();
}

static uint32_t RequiredBits(const CBlockHeader& header)
{
    LOCK(cs_main);
    return GetNextWorkRequired(::ChainActive().Tip(), &header, Params().GetConsensus());
}

static uint32_t HarderBits(uint32_t bits)
{
    arith_uint256 target;
    target.SetCompact(bits);
    target >>= 8;
    return target.GetCompact();
}

//! A complete block on the current tip, with the required nBits or harder ones (more work
//! than required), and a proof of work that meets them.
static std::shared_ptr<CBlock> BlockOnTip(NodeContext& node, bool harder_bits)
{
    CScript script;
    script << OP_TRUE;
    auto block = std::make_shared<CBlock>(BlockAssembler(*node.mempool, Params()).CreateNewBlock(script)->block);
    block->hashMerkleRoot = BlockMerkleRoot(*block);
    const uint32_t required = RequiredBits(*block);
    block->nBits = harder_bits ? HarderBits(required) : required;
    while (!CheckProofOfWork(block->GetPoWHash(), block->nBits, Params().GetConsensus())) ++block->nNonce;
    return block;
}

//! A header on `prev` whose proof of work does not meet its nBits.
static CBlockHeader HeaderWithoutProofOfWork(const CBlockHeader& prev)
{
    CBlockHeader header;
    header.nVersion = prev.nVersion;
    header.hashPrevBlock = prev.GetHash();
    header.nTime = prev.nTime + 1;
    header.nBits = prev.nBits;
    while (CheckProofOfWork(header.GetPoWHash(), header.nBits, Params().GetConsensus())) ++header.nNonce;
    return header;
}


//! A header on `prev` with the given nBits, whose proof of work meets them or not. Its time
//! is more than two target spacings after `prev`, so on regtest the required nBits are the
//! proof-of-work limit whatever the nBits of `prev`.
static CBlockHeader HeaderOn(const CBlockHeader& prev, uint32_t bits, bool valid_pow)
{
    CBlockHeader header;
    header.nVersion = VERSIONBITS_TOP_BITS;
    header.hashPrevBlock = prev.GetHash();
    header.hashMerkleRoot = InsecureRand256();
    header.nTime = prev.nTime + 2 * Params().GetConsensus().nPowTargetSpacing + 1;
    header.nBits = bits;
    while (CheckProofOfWork(header.GetPoWHash(), header.nBits, Params().GetConsensus()) != valid_pow) ++header.nNonce;
    return header;
}

static bool Failed(const uint256& hash)
{
    LOCK(cs_main);
    const CBlockIndex* entry = LookupBlockIndex(hash);
    return entry && (entry->nStatus & BLOCK_FAILED_MASK);
}

static bool ValidEntry(const uint256& hash)
{
    LOCK(cs_main);
    const CBlockIndex* entry = LookupBlockIndex(hash);
    return entry && !(entry->nStatus & BLOCK_FAILED_MASK);
}

BOOST_AUTO_TEST_CASE(batch_keeps_only_headers_with_required_difficulty)
{
    const CBlockIndex* genesis = Tip();
    BOOST_REQUIRE(genesis && genesis->nHeight == 0);

    // The first header does not have the required nBits; the second has no valid proof of work.
    const auto block = BlockOnTip(m_node, /* harder_bits */ true);
    BOOST_REQUIRE(block->nBits != RequiredBits(*block));
    const std::vector<CBlockHeader> batch{block->GetBlockHeader(), HeaderWithoutProofOfWork(block->GetBlockHeader())};

    BlockValidationState state;
    BOOST_CHECK(!g_chainman.ProcessNewBlockHeaders(batch, state, Params()));
    {
        LOCK(cs_main);
        const CBlockIndex* entry = LookupBlockIndex(block->GetHash());
        BOOST_CHECK(entry == nullptr || (entry->nStatus & BLOCK_FAILED_MASK));
        BOOST_CHECK(pindexBestHeader == genesis);
    }

    // The block itself must not be connected either.
    bool new_block = false;
    g_chainman.ProcessNewBlock(Params(), block, /* fForceProcessing */ true, &new_block);
    BOOST_CHECK(Tip() == genesis);
}

BOOST_AUTO_TEST_CASE(failed_difficulty_check_keeps_a_valid_best_header)
{
    const CBlockIndex* genesis = Tip();
    BOOST_REQUIRE(genesis && genesis->nHeight == 0);

    // A valid first block, connected, then a header on it with nBits harder (more work)
    // than required.
    const auto first = BlockOnTip(m_node, /* harder_bits */ false);
    bool new_block = false;
    BOOST_REQUIRE(g_chainman.ProcessNewBlock(Params(), first, true, &new_block));
    const CBlockIndex* first_index = Tip();
    BOOST_REQUIRE(first_index->GetBlockHash() == first->GetHash());

    const auto second = BlockOnTip(m_node, /* harder_bits */ true);

    BlockValidationState state;
    BOOST_CHECK(!g_chainman.ProcessNewBlockHeaders({second->GetBlockHeader()}, state, Params()));
    BOOST_CHECK_EQUAL(state.GetRejectReason(), "bad-diffbits");
    LOCK(cs_main);
    const CBlockIndex* entry = LookupBlockIndex(second->GetHash());
    BOOST_CHECK(entry == nullptr || (entry->nStatus & BLOCK_FAILED_MASK));
    BOOST_CHECK(pindexBestHeader == first_index);
}


//! [0] valid, [1] wrong nBits, [2] valid on [1], [3] wrong nBits, [4] valid, [5] no proof of work.
static std::vector<CBlockHeader> BatchWithSeveralBadHeaders(const CBlockHeader& first)
{
    const uint32_t limit = UintToArith256(Params().GetConsensus().powLimit).GetCompact();
    std::vector<CBlockHeader> batch{first};
    batch.push_back(HeaderOn(batch.back(), HarderBits(limit), true));
    batch.push_back(HeaderOn(batch.back(), limit, true));
    batch.push_back(HeaderOn(batch.back(), HarderBits(limit), true));
    batch.push_back(HeaderOn(batch.back(), limit, true));
    batch.push_back(HeaderOn(batch.back(), limit, false));
    return batch;
}

//! `all_seen`: one call saw the whole batch, so headers [1]..[4] are in the block index
//! (marked failed); otherwise a call may have stopped at the known failed [1] before them.
static void CheckSeveralBadHeadersOutcome(const std::vector<CBlockHeader>& batch, const CBlockIndex* genesis, bool all_seen)
{
    BOOST_CHECK(ValidEntry(batch[0].GetHash()));
    BOOST_CHECK(Failed(batch[1].GetHash()));
    for (size_t i = 2; i <= 4; ++i) {
        BOOST_CHECK_MESSAGE(!ValidEntry(batch[i].GetHash()), "header " << i);
        if (all_seen) BOOST_CHECK_MESSAGE(Failed(batch[i].GetHash()), "header " << i);
    }
    {
        LOCK(cs_main);
        BOOST_CHECK(LookupBlockIndex(batch[5].GetHash()) == nullptr);
        BOOST_CHECK(pindexBestHeader && pindexBestHeader->GetBlockHash() == batch[0].GetHash());
    }
    BOOST_CHECK(Tip() == genesis);
}

BOOST_AUTO_TEST_CASE(several_bad_headers_in_one_batch)
{
    const CBlockIndex* genesis = Tip();
    const auto first = BlockOnTip(m_node, /* harder_bits */ false);
    const auto batch = BatchWithSeveralBadHeaders(first->GetBlockHeader());

    BlockValidationState state;
    BOOST_CHECK(!g_chainman.ProcessNewBlockHeaders(batch, state, Params()));
    BOOST_CHECK(state.IsInvalid());
    CheckSeveralBadHeadersOutcome(batch, genesis, /* all_seen */ true);

    // The valid first block still connects.
    bool new_block = false;
    BOOST_CHECK(g_chainman.ProcessNewBlock(Params(), first, true, &new_block));
    BOOST_CHECK(Tip()->GetBlockHash() == first->GetHash());
}

BOOST_AUTO_TEST_CASE(same_batch_from_many_threads)
{
    const CBlockIndex* genesis = Tip();
    const auto first = BlockOnTip(m_node, /* harder_bits */ false);
    const auto batch = BatchWithSeveralBadHeaders(first->GetBlockHeader());
    // Prefixes of the batch too, so that some threads add the valid header and others
    // reach the bad ones first.
    std::vector<std::thread> threads;
    std::atomic<int> accepted{0};
    for (int t = 0; t < 12; ++t) {
        threads.emplace_back([&, t] {
            const std::vector<CBlockHeader> part(batch.begin(), batch.begin() + 1 + t % batch.size());
            BlockValidationState state;
            if (g_chainman.ProcessNewBlockHeaders(part, state, Params())) ++accepted;
        });
    }
    for (auto& th : threads) th.join();
    BOOST_CHECK_EQUAL(accepted.load(), 2); // only the one-header prefix [0] (t = 0, 6) succeeds
    CheckSeveralBadHeadersOutcome(batch, genesis, /* all_seen */ false);
}

BOOST_AUTO_TEST_CASE(block_difficulty_checked_beyond_its_index_entry)
{
    // A block is checked against the difficulty its parent requires even when the block
    // index already holds its header as valid (added directly here).
    const CBlockIndex* genesis = Tip();
    const auto block = BlockOnTip(m_node, /* harder_bits */ true);
    {
        LOCK(cs_main);
        g_chainman.m_blockman.AddToBlockIndex(block->GetBlockHeader(), block->GetHash());
    }
    bool new_block = false;
    g_chainman.ProcessNewBlock(Params(), block, true, &new_block);
    BOOST_CHECK(Tip() == genesis);
    BOOST_CHECK(Failed(block->GetHash()));
}

BOOST_AUTO_TEST_SUITE_END()
