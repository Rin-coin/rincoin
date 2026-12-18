# Security Policy

This policy covers Rincoin Community Core as developed and released from this repository. For the transition from Rincoin Core 1.1.0, see the [README](README.md#repository-transition).

## Reporting a vulnerability

Email **security@rincoin.tech**. This address is for security reports only; it is not a general support channel.

Please do not open a public GitHub issue for anything that could put users, funds, nodes, or the Rincoin network at risk.

A useful report includes:

* the affected version or commit;
* what an attacker gains: funds, node availability, privacy, consensus divergence;
* steps to reproduce, or a proof of concept if you have one;
* any conditions the attack depends on, such as a specific chain, configuration, or peer topology.

An incomplete report is still worth sending. You may encrypt your report to any of the keys listed under [Keys](#keys). If you would prefer an encrypted reply, include your own public key.

## Keys

These are the keys used to sign releases and tags published from this repository after the transition, and to receive encrypted reports. **Verify the fingerprint before you trust a key**, using more than one of the channels described below.

| Name | Role | Fingerprint |
|------|------|-------------|
| [@ysmreg](https://github.com/ysmreg) | Founder, repository owner, maintainer | (to be added) |
| [@takologi](https://github.com/takologi) | Maintainer, release signing | `FEE1 ACA5 2C65 FF3E BF31 818C B559 5E17 52BC 2A82` |

*More maintainers and their keys will be added over time to ensure a plurality of perspectives and to reduce key-person dependency.*

The roles are described in [GOVERNANCE.md](GOVERNANCE.md#roles).

Signatures made by @takologi's key come from the signing subkey `ABB2 DF8B 79E8 A4E7 6139 4732 B3FF 4116 5803 42CB`. GPG resolves the subkey automatically once the primary key is imported. Verify the primary fingerprint, not the subkey.

### Obtaining and verifying a key

From a public keyserver:

```sh
gpg --keyserver hkps://keys.openpgp.org --recv-keys FEE1ACA52C65FF3EBF31818CB5595E1752BC2A82
```

Via Web Key Directory:

```sh
gpg --auto-key-locate clear,wkd --locate-keys security@rincoin.tech
```

Then, in every case:

```sh
gpg --fingerprint FEE1ACA52C65FF3EBF31818CB5595E1752BC2A82
```

Different channels may serve byte-different copies of the same key. **Compare fingerprints, not file hashes.**

## Verifying a release

Every release published from this repository after the transition comes with a `SHA256SUMS.txt` covering all archives and a detached signature `SHA256SUMS.txt.asc`:

```sh
gpg --verify SHA256SUMS.txt.asc SHA256SUMS.txt
sha256sum -c SHA256SUMS.txt --ignore-missing
```

Release tags are signed with the same key, so `git verify-tag <tag>` checks the source independently of the published binaries. If a signature does not verify, do not run the binary, and report it to the address above.

### Earlier releases

The Rincoin Core releases already published here remain available unchanged. Releases v1.1.0-rc1 to v1.1.0 (their tags and `SHA256SUMS.asc`) are signed with this key:

| Name | Releases | Fingerprint |
|------|----------|-------------|
| [@Aevust](https://github.com/Aevust) | v1.1.0-rc1, -rc2, -rc3, v1.1.0 | `ED20 B635 4EE4 526D 01F8 3B53 8B6E 3BF4 5C71 4ECA` |

The signatures come from its subkey `0ED9 9C46 B219 2E37 5381 EF4A C5BE F8A9 FA06 C16F`. These releases name their checksum file `SHA256SUMS`:

```sh
gpg --verify SHA256SUMS.asc SHA256SUMS
```

This key is listed for verifying these releases. It is not used for releases made after the transition or for security reports.

The older releases v0.1.0 and v1.0.1, and the tags v1.0.1 to v1.0.3, are not signed and have no published checksums, so they cannot be verified this way.

## Supported versions

| Version | Status |
|---------|--------|
| Rincoin Community Core 1.2.1 | Supported. |
| Rincoin Community Core 1.2.0 | Upgrade to 1.2.1. Published at [rincoin-community/rincoin-core](https://github.com/rincoin-community/rincoin-core/releases/tag/v1.2.0). |
| Rincoin Community Core 1.1.0 | Stopped at block 839,999 by design. Upgrade to 1.2.1. |
| Rincoin Core 1.1.0 | Follows the other chain since block 840,010. Continued separately at [rincoin-core/rincoin](https://github.com/rincoin-core/rincoin); report issues with it there. To move to the Community Core chain, see the [migration guide](doc/migration-to-community-chain.md). |
| Earlier releases | Not supported. |
| `dev` branch | Not a release; no support commitment. |

Rincoin is a fork of Litecoin Core, which is a fork of Bitcoin Core. A vulnerability inherited from either upstream is in scope here if it affects Rincoin, but please also report it upstream.

## How reports are handled

Reports are acknowledged as promptly as possible; this is a small volunteer project. Security-sensitive matters may be discussed privately while a vulnerability is investigated and fixed, and details are published once that no longer creates unnecessary risk. Reporters are kept informed, publication timing is agreed with them, and they are credited in the release notes unless they ask otherwise. If a flaw is actively exploited, what users need to protect themselves is published without waiting for a fix.

There is no bug bounty.

## Official channels

* **Repository:** [github.com/Rin-coin/rincoin](https://github.com/Rin-coin/rincoin)
* **Security reports:** security@rincoin.tech (see [Reporting a vulnerability](#reporting-a-vulnerability))
* **Community development:** [github.com/rincoin-community](https://github.com/rincoin-community), [www.rincoin.tech](https://www.rincoin.tech), [Rincoin Community Forge Discord](https://discord.gg/XFDkSqeUPQ)

*Further channels may be added later.*

## Non-security bugs

For ordinary bugs, use the [issue tracker](https://github.com/Rin-coin/rincoin/issues). For how to contribute, see [CONTRIBUTING.md](CONTRIBUTING.md) and [BRANCHES.md](BRANCHES.md).
