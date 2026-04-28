# BGP Simulator

Simulates Internet-scale BGP routing using real CAIDA AS-relationship data. Given a set of origin announcements, it propagates routes through the AS graph using Gao-Rexford export rules and dumps every AS's final routing table to CSV.

## Build

```bash
c++ -I include src/*.cpp -std=c++23
```

## Run

**Unit tests + default simulation** (reads from `input/`, writes `ribs.csv`):
```bash
./a.out
```

**Against a specific dataset:**
```bash
./a.out <caida_file> <anns_file> <rov_asns_file> <output_file>
```

## Testing against provided benchmarks

Three benchmark datasets are included under `bench/bench/`. Each contains a CAIDA topology file, announcements, ROV-enabled ASNs, and the expected output.

**prefix** — single prefix announced from two origin ASes (one ROV-invalid):
```bash
./a.out bench/bench/prefix/CAIDAASGraphCollector_2025.10.16.txt \
        bench/bench/prefix/anns.csv \
        bench/bench/prefix/rov_asns.csv \
        /tmp/prefix_out.csv
./compare_output.sh bench/bench/prefix/ribs.csv /tmp/prefix_out.csv
```

**many** — many prefixes, multiple origins with mixed ROV-validity:
```bash
./a.out bench/bench/many/CAIDAASGraphCollector_2025.10.16.txt \
        bench/bench/many/anns.csv \
        bench/bench/many/rov_asns.csv \
        /tmp/many_out.csv
./compare_output.sh bench/bench/many/ribs.csv /tmp/many_out.csv
```

**subprefix** — two prefixes where one is a subprefix of the other:
```bash
./a.out bench/bench/subprefix/CAIDAASGraphCollector_2025.10.16.txt \
        bench/bench/subprefix/anns.csv \
        bench/bench/subprefix/rov_asns.csv \
        /tmp/subprefix_out.csv
./compare_output.sh bench/bench/subprefix/ribs.csv /tmp/subprefix_out.csv
```

All three should print `✓ Files match perfectly!`.

## How it works

Propagation runs in three phases following standard BGP export policy:

1. **Upward** — each AS sends its RIB to its providers (tagged `CUSTOMER`), tier by tier from leaves up
2. **Peer** — all ASes exchange RIBs with peers simultaneously
3. **Downward** — each AS sends its RIB to its customers (tagged `PROVIDER`), top-down

Within each phase, all ASes at a given rank send first, then all receivers process. This keeps results independent of processing order within a tier.

When two routes compete for the same prefix, the winner is picked by relationship (customer > peer > provider > origin), then shorter AS-path, then lower next-hop ASN as a tiebreaker.

## ROV

ASes with an ROV policy silently drop any announcement where `rov_invalid == true` before it enters their queue. The flag is carried unchanged through every hop, so any ROV-enabled AS along the path will drop it independently. Set the flag on announcements before calling `propagate()`; `assign_rov_policies()` handles bulk assignment.

## Data structures

**`ASGraph`** — stores adjacency in three parallel `vector<vector<int>>` (providers, customers, peers) indexed by a compact integer rather than raw ASN. `asn_to_index` / `index_to_asn` handle conversion. This avoids hash-map lookups in the hot propagation loop.

**`Announcement`** — one BGP route: prefix string, AS-path (origin at index 0, appended oldest-first, reversed on output), next-hop ASN, relationship tag, and `rov_invalid` flag.

**`BGP` / `ROV`** — per-AS routing state. `local_rib` holds the best route per prefix; `received_queue` accumulates incoming announcements until `process_queue()` runs. `ROV` overrides `enqueue()` to drop invalid routes before they hit the queue.

**Rank vector** — `compute_rank()` returns `ranks[r]` = all AS indices at tier `r`, computed by BFS up through provider edges. Tier 0 is leaf ASes (no customers).

## Output

`ribs.csv`, one row per (AS, prefix), sorted by ASN then prefix:


asn,prefix,as_path

AS-path is newest-first (receiving AS on the left, origin on the right), hyphen-separated.
