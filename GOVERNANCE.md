# Governance

This document describes how the original Rincoin repository, [Rin-coin/rincoin](https://github.com/Rin-coin/rincoin), and its development process are governed. The repository does not govern the Rincoin network and is not a source of truth for its rules. It follows the network: its software is kept compatible with the Rincoin network as it currently operates, on the chain described in the [README](README.md#repository-transition).

## Scope

This document governs this repository. At this time, the [Rincoin Improvement Proposals (RIPs)](https://github.com/Aevust/rincoin-rips) are not a source of truth for this repository or its software, and the references to them in earlier versions of [SECURITY.md](SECURITY.md) no longer apply. Revised proposals may be adopted later through the processes described in this document.

Rincoin Core 1.1.0 is continued separately at [rincoin-core/rincoin](https://github.com/rincoin-core/rincoin), under its own rules. This document does not govern that repository.

## Principles

- **Open participation.** Anyone may propose changes, review code, test releases, operate infrastructure, or otherwise contribute. Contributions are considered on their merits rather than on affiliation.
- **Technical merit.** Decisions are based primarily on technical reasoning, security, compatibility, and long-term maintainability.
- **Peer review.** Important changes receive review proportionate to their risk and impact.
- **Transparency.** Development and ordinary project decisions take place publicly whenever practical.
- **Compatibility with the network.** The software implements the consensus rules the network runs. Maintainers publish software; they do not determine consensus.

## Roles

### Founder and repository owner

The founder of Rincoin, [@ysmreg](https://github.com/ysmreg), owns the [Rin-coin](https://github.com/Rin-coin) organization. The owner grants and removes repository access, appoints maintainers, and decides on the direction of this repository, including the transition described in the [README](README.md#repository-transition).

### Maintainers

Maintainers are trusted contributors appointed by the owner. They review and merge changes, coordinate and sign releases, and keep the development process working. Maintainer status rests on sustained contribution, technical competence, judgement, and trust. Repository access is a practical responsibility, not ownership of the project or the network.

Current maintainers:

| Name | Responsibilities |
|------|------------------|
| [@ysmreg](https://github.com/ysmreg) | Repository administration, review |
| [@takologi](https://github.com/takologi) | Development, review, release preparation and signing |

*More maintainers will be added over time to ensure a plurality of perspectives and to reduce key-person dependency.*

### Contributors and reviewers

Anyone contributing code, documentation, testing, review, research, infrastructure work, or technical discussion is a contributor. No permission is required to participate. Anyone may review a proposed change; review from contributors with relevant experience carries greater weight on specialized or high-risk changes.

## Decision making

For ordinary changes, maintainers determine whether a pull request has received sufficient review and testing to be merged. The branches that changes target are described in [BRANCHES.md](BRANCHES.md).

For larger or controversial changes, maintainers seek broader technical discussion and rough consensus among active contributors before proceeding.

Changes to this document, to repository access, and to the direction of the repository require the owner's approval.

A maintainer may decline or postpone a change because of technical risk, insufficient review, unclear benefit, maintenance cost, or incompatibility with the direction of the repository.

## Consensus changes

A change to consensus rules is a proposal to the network. It requires a higher standard than ordinary software changes and normally includes:

1. a clear public proposal and rationale;
2. discussion of compatibility, security, and economic consequences;
3. implementation and independent review;
4. appropriate testing;
5. communication with affected network participants before activation.

Merging or releasing code does not establish consensus. Miners, node operators, exchanges and users decide which rules they run; the software released here follows the rules the network has adopted.

The consensus rules of the chain from block 840,000 are specified, together with the review and testing behind them, in [rincoin-community/consensus-840k](https://github.com/rincoin-community/consensus-840k). Rincoin Community Core, developed in this repository, implements that specification.

## Security exceptions

Security-sensitive matters may be discussed privately while a vulnerability is investigated or fixed. Relevant information is disclosed publicly once doing so no longer creates unnecessary risk. See [SECURITY.md](SECURITY.md).

## Evolving this document

This governance model is intentionally lightweight. Changes to it are proposed publicly as pull requests and require the owner's approval.
