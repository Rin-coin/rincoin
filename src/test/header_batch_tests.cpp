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

#include <boost/test/unit_test.hpp>

#include <memory>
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

BOOST_AUTO_TEST_SUITE_END()
