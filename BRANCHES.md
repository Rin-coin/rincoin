# Branches

This document describes the long-lived branches of this repository.

Branch names describe development lines. They are not release identifiers: **published release tags and release notes are the reference for released software**.

## Quick answer

To develop for Rincoin: fork the repository, branch from **`dev`**, and open a pull request against **`dev`**.

The exception is a fix to the currently released version, which targets `master` and is then merged back into `dev`, so the fix is not lost from the next release.

## `dev`

`dev` is the integration point for ordinary development.

Reviewed work lands here: features, maintenance, testing, build and infrastructure changes, upstream integrations, and documentation. The tip of `dev` is expected to build and pass tests, but it is **not** a release and should not be treated as production software merely because it builds.

## `master`

`master` contains stable code. It tracks the software that has been released, is updated from `dev` when a release is prepared, and release tags are created on it. Between releases it changes only for fixes to the released version.

For deployed nodes, use a published release (see the [README](README.md#the-two-implementations)) rather than building any branch.

## Archived and historical branches

- `archive/rincoin-core-1.1` preserves the previous `master`: the Rincoin Core 1.1.0 source and the transition documents. It is read-only. Rincoin Core 1.1.0 is continued separately at [rincoin-core/rincoin](https://github.com/rincoin-core/rincoin).
- Older release branches (`0.8` to `0.21`, `24.x`, `v1.1`) are kept unchanged as history.

The earlier Rincoin Community Core 1.0/1.1 line and its branch `legacy-1.1` remain in [rincoin-community/rincoin-core](https://github.com/rincoin-community/rincoin-core).

## Development lines and topic branches

Work on a larger, named development line uses a branch under its area, for example `consensus/<codename>` for a consensus workstream. Such a branch is created from `dev` and merged back into `dev` when the work is agreed.

Smaller work uses ordinary topic branches named `<area>/<slug>`, also based on `dev`.

The existence of a branch does not mean that its work has been accepted or scheduled for release. A change becomes part of Rincoin Community Core through the review process described in [CONTRIBUTING.md](CONTRIBUTING.md) and [GOVERNANCE.md](GOVERNANCE.md).

### Consensus at height 840,000

The specification of the consensus rules from block height **840,000**, with the review and testing behind it, is maintained in [rincoin-community/consensus-840k](https://github.com/rincoin-community/consensus-840k).

Consensus-sensitive changes follow the process in [GOVERNANCE.md](GOVERNANCE.md#consensus-changes) in addition to the normal review workflow: they are developed on their own `consensus/<codename>` branch, reach `dev` through review, and become production software only as part of a published release.

## Summary

| Branch | Purpose | Base new work on it? |
| ------ | ------- | -------------------- |
| `dev` | integration | **yes** |
| `master` | stable code; release tags | only fixes to the released version |
| `archive/rincoin-core-1.1` | previous `master` (Rincoin Core 1.1.0) | no |
| `consensus/<codename>` | a named consensus workstream | by arrangement |
| `<area>/<slug>` | topic branches | they are the normal unit of work |
