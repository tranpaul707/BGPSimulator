# BGP Simulator

[![Tests](https://github.com/tranpaul707/BGPSimulator/actions/workflows/test.yml/badge.svg?branch=prod)](https://github.com/tranpaul707/BGPSimulator/actions/workflows/test.yml)

Simulates Internet-scale BGP routing on the real AS graph (78,370 networks, from CAIDA), and shows how Route Origin Validation (ROV) stops prefix hijacks.

**Live demo: https://paul-bgpsim.com/**

## Why it matters

BGP lets any network announce any IP prefix, and its neighbors will believe it. A misconfigured or malicious network can hijack another network's traffic this way. ROV defends against this: networks that use it drop announcements whose origin doesn't match a signed record. This simulator measures how far a hijack spreads, and how many networks ROV protects, depending on which networks use it.

## Results

The output matches the expected results of all three benchmark datasets, row for row (checked December 2026). Timings are from an Apple M-series laptop with 10 cores, built with `-O3`, median of three runs:

| Benchmark | What it covers | Output rows | Propagation, 1 thread | Propagation, 10 threads | Total run, 10 threads | Peak memory |
|---|---|---|---|---|---|---|
| `prefix` | One prefix announced by two origin ASes, one of them ROV-invalid | 78,022 | 0.05 s | 0.05 s | 0.15 s | 90 MB |
| `subprefix` | Two prefixes, one a subprefix of the other | 155,385 | 0.09 s | 0.08 s | 0.22 s | 145 MB |
| `many` | Many prefixes and origins with mixed ROV validity | 2,963,832 | 1.43 s | 0.51 s | 1.69 s | 1.5 GB |

With many prefixes, multithreading makes propagation 2.8 times faster. The single-prefix benchmarks gain nothing, because one prefix runs on one thread. Total run time also includes reading the graph and writing the CSV.

## Features

- **C++23** simulator: Gao-Rexford route propagation, ROV, and per-AS routing tables for the full CAIDA graph
- **Multithreaded**: prefixes are split into batches that run on separate threads (`std::thread`)
- **Tested on every push and pull request** with GitHub Actions: unit tests, the three benchmarks at 1 and 4 threads, and builds with ThreadSanitizer, AddressSanitizer and UndefinedBehaviorSanitizer
- **Website** in plain JavaScript, with the full-graph simulation running in a Cloudflare Worker; a test checks that its JavaScript engine gives the same results as the C++ simulator

## Build

Needs a compiler that supports `-std=c++23`: GCC 11 or newer, or Clang 17 or newer (Xcode 16 or newer on macOS).

```bash
c++ -O3 -I include src/*.cpp -std=c++23 -pthread
```

Leave out `-O3` and the simulator runs several times slower.

## Run

**Unit tests + default simulation** (reads from `input/`, writes `ribs.csv`):
```bash
./a.out
```

**Against a specific dataset:**
```bash
./a.out <caida_file> <anns_file> <rov_asns_file> <output_file> [threads]
```

Propagation uses every CPU core by default. Pass `threads` to limit it; the output is the same either way.

## Benchmarks

To check all three benchmarks against the expected results:

```bash
tests/check_benchmarks.sh ./a.out
```

`tests/benchmarks/` holds each benchmark's announcements, its ROV list and a checksum of its expected output. All three use the graph in `input/CAIDA.txt`. GitHub Actions runs this check, the unit tests and sanitizer builds on every push to `dev` and `prod` and on every pull request.

The full expected outputs are not included in this repo or on the website because of their size (the `many` output alone is about 3 million rows). You can build your own with the same layout:

| File | Contents |
|---|---|
| CAIDA topology | An AS-relationships file from [CAIDA](https://www.caida.org/catalog/datasets/as-relationships/), or `input/CAIDA.txt` |
| `anns.csv` | Header `seed_asn,prefix,rov_invalid`, then one announcement per row |
| `rov_asns.csv` | One ROV-enabled ASN per line |
| `ribs.csv` | Expected output, in the format described under [Output](#output) |

Run the simulator on your files, then compare the result with the expected output:

```bash
mkdir -p bench/custom
printf 'seed_asn,prefix,rov_invalid\n1,10.0.0.0/24,False\n25,10.0.0.0/24,True\n' > bench/custom/anns.csv
printf '174\n43\n68\n27\n' > bench/custom/rov_asns.csv

./a.out input/CAIDA.txt bench/custom/anns.csv bench/custom/rov_asns.csv /tmp/custom_out.csv
./compare_output.sh bench/custom/ribs.csv /tmp/custom_out.csv
```

The expected `ribs.csv` has to come from somewhere other than the code being tested, such as another BGP simulator. To check only that a change didn't alter the results, save the output from before the change as `ribs.csv`.

## How it works

Propagation runs in three phases following standard BGP export policy:

1. **Upward** — each AS sends its RIB to its providers (tagged `CUSTOMER`), tier by tier from leaves up
2. **Peer** — all ASes exchange RIBs with peers simultaneously
3. **Downward** — each AS sends its RIB to its customers (tagged `PROVIDER`), top-down

Prefixes don't affect each other, so they are split into batches that run on separate threads. Each batch has its own routing state and shares the read-only graph. A run with one prefix uses one thread.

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

```
asn,prefix,as_path
```

AS-path is newest-first (receiving AS on the left, origin on the right), written as a quoted tuple: `"(4, 1, 2)"`, or `"(2,)"` for a single AS.

## Website

Live at https://paul-bgpsim.com/

`web/` visualizes the simulation: a 15-AS walkthrough that runs in the browser, and the full CAIDA graph, which runs in a Cloudflare Worker. The Worker keeps the graph private and returns only the result of each run.

```bash
cd web
npm install
npm run dev        # local preview
npm test           # compares engine.js with the C++ simulator on the full graph
npx wrangler login # once
npm run deploy     # publish to Cloudflare
```

These scripts first build `data/topology.bin` (bundled into the Worker) and `public/networks.bin` (ASNs and ranks for the map) from `input/CAIDA.txt`. Both are ignored by git.

The live site always matches the `prod` branch on GitHub: `npm run deploy` stops if you are on another branch, have uncommitted changes, or differ from `origin/prod`.

- `public/engine.js` is a JavaScript port of `propagate()`, shared by the browser and the Worker. If you change the routing rules in C++, change them there too; `npm test` fails if the two disagree.
- `src/worker.js` serves `GET /api/run?owner=<asn>&attacker=<asn>&rov=<none|file|10|100|1000|10000>`. `attacker` and `rov` are optional.
- The rate limit is 30 runs per minute per IP address, set under `ratelimits` in `wrangler.jsonc`. Cloudflare counts it separately in each of its locations, so it is approximate.

Network data: The CAIDA UCSD AS Relationships Dataset - October 2025, https://catalog.caida.org/dataset/as_relationships_serial_2

`input/CAIDA.txt` is included with CAIDA's permission, for non-profit and educational use only. For any other use, download the dataset from CAIDA yourself and follow its [Acceptable Use Agreement](https://www.caida.org/about/legal/aua/public_aua/).
