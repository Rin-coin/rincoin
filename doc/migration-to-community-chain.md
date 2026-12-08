# Moving from Rincoin Core 1.1.0 to the Community Core chain

This guide is for people who run **Rincoin Core 1.1.0** (or a wallet, pool or service built on it) and want to follow the chain followed by **Rincoin Community Core 1.2.0**. It describes what carries over, what does not, and how to switch a node and its wallet.

Since block 840,010 the two implementations follow different chains. Both chains share every block through 840,009. See [Two implementations](../README.md#the-two-implementations) in the README for the release links and the reference hashes of block 840,010.

## What carries over and what does not

- **Keys and addresses carry over.** Both implementations use the same wallet format. A `wallet.dat` from Rincoin Core 1.1.0 opens in Rincoin Community Core 1.2.0 and controls the same addresses.
- **Coins you held at block 840,009 exist on both chains.** Spending them on one chain does not spend them on the other. Each chain's replay protection prevents a transaction made for one chain from being valid on the other.
- **Coins received only on the Rincoin Core 1.1.0 chain after block 840,009 do not carry over.** This includes payments, exchange withdrawals and mining rewards that exist only on that chain. Switching software does not move them.
- **Coins received on the Community Core chain are found** once your node has synchronized, provided the wallet holds their keys.
- **Switching is not an ordinary upgrade.** Your node stops following one chain and starts following the other.

## Check which chain your node follows

On a node that has reached block 840,010, run `getblockhash 840010` (in the GUI: *Window → Console*; in a terminal: `rincoin-cli getblockhash 840010`) and compare the result with the table in the [README](../README.md#the-two-implementations). The current block height does not identify the chain. Do this before you stop the node.

## Before you start

1. Pause mining, automated payments and anything else that sends or receives coins through the node, then stop Rincoin Core 1.1.0 cleanly (`stop`, or *File → Exit* in the GUI) and wait until it has exited.
2. Back up every wallet file (`wallet.dat`, or the `wallets/` directory) and keep the backup offline. If you use an external wallet directory (`-walletdir`), back that up too.
3. Download **Rincoin Community Core 1.2.0** and verify it before running it, as described in its [SECURITY.md](https://github.com/rincoin-community/rincoin-core/blob/v1.2.0/SECURITY.md#verifying-a-release).
4. Never run both implementations against the same data directory at the same time.

## Option A: new data directory, existing wallet (recommended)

This is the simplest and most robust way. The node downloads and validates the Community Core chain from the network; only the wallet is reused.

1. Make sure Rincoin Core 1.1.0 is still stopped.
2. Create a new, empty data directory for Rincoin Community Core.
3. Copy your wallet files into it: `wallet.dat` into the new directory, or the whole `wallets/` directory if you have one.
4. If you used a `rincoin.conf`, copy it as well and review it. Remove any `connect=` or `addnode=` lines that point to nodes on the Rincoin Core 1.1.0 chain.
5. Start Rincoin Community Core 1.2.0 with the new data directory (`-datadir=<path>`, or choose it in the GUI's first-start dialog) and wait for it to synchronize. The wallet is scanned while the chain is downloaded; until the node has caught up, the wallet shows its history as unconfirmed.
6. Check `getblockhash 840010` against the Community Core hash, then continue with [After switching](#after-switching).

Full synchronization takes longer than Option B (about an hour in testing, against a few minutes), and needs the disk space of a full node unless you enable pruning.

## Option B: reuse the existing data directory (advanced)

This avoids downloading the shared history again. It needs the blocks and undo data from block 840,010 onward. On a pruned node, check `getblockchaininfo` first: `pruneheight` must be 840010 or lower, otherwise use Option A. Work on a copy of the data directory.

Commands are for the GUI console; in a terminal, prefix them with `rincoin-cli` and select the correct data directory.

1. Start **Rincoin Core 1.1.0** on the copy with `-networkactive=0`. Check that `getblockhash 840010` returns the Rincoin Core 1.1.0 hash, then disconnect that branch:

   ```text
   invalidateblock 00000001e6bb3bbe957d5e7b30040339bb204631ca70fe7d44bfc40e1881962c
   getblockcount
   ```

   Expect height **840009**. If the command fails or the height differs, stop and use Option A. Stop the node with `stop`.

2. Start **Rincoin Community Core 1.2.0** on the same copy with `-networkactive=0 -persistmempool=0`, without `-reindex`, and clear any earlier rejection of the Community Core branch:

   ```text
   reconsiderblock 000000031c1c3b8017518e42e229583dc15ea943059435a8ae65431a8768a0bb
   ```

   `Block not found` is the usual answer: Rincoin Core 1.1.0 did not store the Community Core branch, so the block comes from peers in the next step. Do not reconsider block 840009 instead: that undoes the invalidation from step 1.

3. Review `rincoin.conf` as in Option A, step 4, then run `setnetworkactive true`. The node disconnects peers that still serve the Rincoin Core 1.1.0 chain, so it may show no connections for a minute or two before it finds Community Core peers. Wait for synchronization, check `getblockhash 840010` against the Community Core hash, and continue with [After switching](#after-switching).

If Rincoin Community Core is started on a data directory that still has the Rincoin Core 1.1.0 branch connected, it first stays on that branch and may even accept further blocks of it. It leaves the branch when it receives a block with a Rincoin Core 1.1.0 transaction, which it rejects, and then switches to the Community Core chain by itself. Until then the node and its wallet show the Rincoin Core 1.1.0 chain. Step 1 makes the switch explicit and immediate; do not rely on the automatic one, especially on a node used for mining or payments.

## After switching

Check your balance and recent transactions before resuming payments or mining. Activity that exists only on the Rincoin Core 1.1.0 chain stays in the wallet's history:

- **Mining rewards** from Rincoin Core 1.1.0 blocks show as orphaned and are not counted in the balance. Nothing needs to be done.
- **Payments received** only on that chain show with 0 confirmations and are not counted in the balance.
- **Payments sent** only on that chain show with 0 confirmations. The node does not accept them, so they are not sent again. If such a transaction spent coins you held at block 840,009, those coins are still unspent on the Community Core chain, but the wallet keeps them reserved until you abandon the transaction: `abandontransaction <txid>` (in the GUI: right-click the transaction → *Abandon transaction*). If the same coins were also spent on the Community Core chain, the wallet marks the transaction as conflicted instead, and nothing needs to be done.

To abandon all such sent transactions at once from a terminal (needs `jq`; run it before you send anything new):

```sh
rincoin-cli listtransactions "*" 100000 0 true \
  | jq -r '.[] | select(.category=="send" and .confirmations==0 and (.abandoned|not)) | .txid' \
  | sort -u | xargs -n1 rincoin-cli abandontransaction
```

Abandoning only marks the transaction in your wallet; the node refuses to abandon a transaction that is waiting in its memory pool.

Finally:

- Generate new receiving addresses for future payments if you want a clean separation from activity on the other chain.
- Pools and miners: point payout addresses and node connections at Community Core infrastructure only after the node has switched.

## Electrum-type wallets, pools and services

- **Electrum-type wallets** (for example Electrin or Komodo Wallet) follow the chain of the server they connect to. Your seed does not need to change; choose servers that follow the Community Core chain.
- **Pools and miners:** a pool's chain decides which chain your work and rewards are on. Check it with the pool before pointing hashrate at it.
- **Exchanges and services:** before depositing, confirm which chain the service credits. A deposit sent on the chain a service does not support is not credited automatically. Contact the service with the transaction ID if this has happened.

The [Chain status](https://www.rincoin.tech/chain-status) page lists services by the chain they follow and describes recovery options.

## Getting help

Ask in the [Rincoin Community Forge Discord](https://discord.gg/XFDkSqeUPQ) or open an [issue](https://github.com/Rin-coin/rincoin/issues). Never share seed words, private keys or wallet files with anyone offering help.
