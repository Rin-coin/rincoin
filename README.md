<p align="center"><img src="src/qt/res/icons/rincoin-genesis.png" alt="Rincoin's original flower logo" width="128"></p>

# Rincoin

![License](https://img.shields.io/badge/license-MIT-green.svg)

Rincoin (RIN) is a decentralized proof-of-work cryptocurrency founded by 七夕凛 ([@ysmreg](https://github.com/ysmreg)), derived from Litecoin Core and, through it, Bitcoin Core. Its RinHash algorithm combines BLAKE3, Argon2d and SHA3-256 to support broad, accessible mining. This is the original Rincoin repository.

## Repository transition

**This repository is in a transition period.** Following discussions with Rincoin's founder, 七夕凛, it is preparing to bring development back to the original repository using Community Core as the basis and supporting the chain currently followed by **Rincoin Community Core 1.2.0**, with Rincoin's original flower logo. The founder supports this direction; his [public review](https://github.com/Rin-coin/rincoin/pull/11#pullrequestreview-6210232323) calls for the repository to reflect adoption by users and service operators. Supporting exchanges, pools and payment services are listed in the [chain status guide](https://www.rincoin.tech/chain-status).

### Current state

The default-branch source and latest published release here remain **Rincoin Core 1.1.0**, which follows a different chain. Building the current source builds that implementation. The repository's history, existing releases and attribution will be preserved. The repository's [GOVERNANCE.md](GOVERNANCE.md) and [SECURITY.md](SECURITY.md) describe the transition, and a [migration guide](doc/migration-to-community-chain.md) explains how to move from Rincoin Core 1.1.0. Other documents that still describe Rincoin Core 1.1.0, such as the release process, are marked as such and will be updated together with the code.

Different validation rules took effect at block 840,000 on 30 November 2026. Both chains share every block through 840,009 and diverge at 840,010. Each implementation rejects the other branch under its own validation rules.

### The two implementations

| | Rincoin Community Core 1.2.0 | Rincoin Core 1.1.0 |
| :--- | :--- | :--- |
| Repository | [rincoin-community/rincoin-core](https://github.com/rincoin-community/rincoin-core) | [rincoin-core/rincoin](https://github.com/rincoin-core/rincoin), continued separately; earlier releases also in this repository |
| Release | [v1.2.0](https://github.com/rincoin-community/rincoin-core/releases/tag/v1.2.0) | [v1.1.0](https://github.com/Rin-coin/rincoin/releases/tag/v1.1.0) |
| Security policy and signing key | [Community Core SECURITY.md](https://github.com/rincoin-community/rincoin-core/blob/v1.2.0/SECURITY.md#verifying-a-release) | [Rincoin Core SECURITY.md](https://github.com/rincoin-core/rincoin/blob/master/SECURITY.md) |
| Explorer | [explorer.rincoin.tech](https://explorer.rincoin.tech) | [explorer.rincoin.org](https://explorer.rincoin.org) |
| Block 840,010 hash | `000000031c1c3b8017518e42e229583dc15ea943059435a8ae65431a8768a0bb` | `00000001e6bb3bbe957d5e7b30040339bb204631ca70fe7d44bfc40e1881962c` |

On a node that has reached block 840,010, run:

```sh
rincoin-cli getblockhash 840010
```

In the GUI console, enter `getblockhash 840010`. Compare the result with the table, not the current block height. A “Block height out of range” error does not identify the chain.

The earlier **Rincoin Community Core 1.1.0** stops at block 839,999 by design. It is not the same implementation as **Rincoin Core 1.1.0**; the version number alone is insufficient.

| Mainnet rule | Rincoin Community Core 1.2.0 | Rincoin Core 1.1.0 |
| :--- | :--- | :--- |
| Replay protection from block 840,000 | ECDSA signatures require `SIGHASH_FORKID`, with fork ID 840 | Ordinary transactions require version `0x52494E33` (RIN3) |
| Subsidy schedule | 4, 2, 1 and 0.6 RIN from heights 840,000, 2,100,000, 4,200,000 and 6,300,000; zero from 234,587,500 | Same steps down to 0.6 RIN, continuing indefinitely under the current rules |
| Supply limit | Subsidy schedule capped at 168,000,000 RIN | No finite subsidy cap enforced |

This is a summary, not an exhaustive compatibility specification. Further details and other deployment differences are documented in the [Community Core 1.2.0 release notes](https://github.com/rincoin-community/rincoin-core/blob/v1.2.0/doc/release-notes-rincoin.md) and [Rincoin Core 1.1.0 release notes](doc/release-notes/rincoin/release-notes-1.1.0.md).

### What the transition means

- **Community Core users:** the planned transition preserves the chain you already use. It does not require adopting the Rincoin Core 1.1.0 chain.
- **Rincoin Core 1.1.0 users:** moving to a future Community-compatible release changes the chain your node and wallet follow. Transactions and mining rewards that exist only on the Rincoin Core 1.1.0 branch do not transfer to the Community Core branch. This is not an ordinary maintenance upgrade; see the [migration guide](doc/migration-to-community-chain.md).
- **Services and miners:** confirm that the sending chain or pool matches the chain accepted by the receiving service or payout destination. An address, ticker or logo is insufficient; changing wallet software does not convert coins between chains.

### What to do now

To use the Community Core chain now, download the **Community Core 1.2.0** release linked above. Verify each implementation's downloads using its published signing key. For chain identification and recovery guidance, see [Chain status](https://www.rincoin.tech/chain-status).

The implementation changes will be reviewed and tested before a new release is published here. To move an existing Rincoin Core 1.1.0 node or wallet to the Community Core chain now, follow the [migration guide](doc/migration-to-community-chain.md). Updates to the transition plan will be linked from this section. The repository transition does not itself stop the separate chain or move anyone's node automatically.

---

## Key specifications

| Feature | Specification |
| :--- | :--- |
| Coin / ticker | Rincoin / RIN |
| Consensus | Proof of Work using RinHash |
| Target block interval | 60 seconds |
| Initial block subsidy | 50 RIN; halved every 210,000 blocks before height 840,000 |
| Difficulty adjustment | Dark Gravity Wave, every block from height 30,000 |
| P2PKH address prefix | `R` (Base58 version byte 60) |
| Network ports | P2P: 9555; RPC: 9556 |
| Network magic | `0x52 0x49 0x4E 0x43` ("RINC") |

### RinHash

RinHash applies three stages to the block header: **BLAKE3**, the memory-hard **Argon2d** stage, and **SHA3-256**, producing a 256-bit proof-of-work hash:

```text
SHA3-256(Argon2d(BLAKE3(block_header)))
```

The memory-hard stage is intended to increase the cost of specialized mining hardware; it does not guarantee permanent ASIC resistance.

## Building Rincoin

Build instructions for the source in this repository:

- [Unix build notes](doc/build-unix.md)
- [Windows build notes](doc/build-windows.md)

## Communities and contributions

- **Rincoin Community Forge:** [Discord](https://discord.gg/XFDkSqeUPQ) · [rincoin.tech](https://www.rincoin.tech/)
- **Rincoin Core:** [Discord](https://discord.gg/H4Du5YuqFa) · [rincoin.org](https://rincoin.org/)

Code contributions, testing, review and documentation improvements are welcome. Rincoin builds on the work of its contributors and the Bitcoin and Litecoin communities.

## Security and license

Back up your wallet before making changes. Never share seed words, private keys or `wallet.dat`. See [SECURITY.md](SECURITY.md) for this repository's security policy.

Rincoin is released under the MIT license. See [COPYING](COPYING).
