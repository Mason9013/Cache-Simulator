# Cache Simulator

A cache simulation suite implemented in C++ that models several cache configurations and replacement policies using memory access traces.

## Build

```bash
make
```

## Test

```bash
make test
```

Runs all three traces and compares output against correct results, printing PASSED or FAILED for each.

## Run manually

```bash
./cache_sim <trace_file> <output_file>
```

## Simulations

**Direct Mapped Cache** — Simulates a direct mapped cache across four sizes (1KB, 4KB, 16KB, 32KB) with a 32-byte cache line, tracking hits and accesses for each.

**Set Associative Cache** — Simulates a 16KB cache with four associativity configurations (2, 4, 8, and 16-way) using LRU replacement.

**Fully Associative Cache** — Simulates a 16KB fully associative cache using two replacement policies: LRU and hot-cold bit replacement.

**Two-Level Cache (Write-Through)** — Simulates a 4KB 4-way L1 and 64KB 8-way L2 cache hierarchy with a write-through policy, reporting hit rates for both levels.

**Two-Level Cache (Write-Back)** — Same hierarchy as above but with a write-back policy, tracking dirty block evictions from L1 back to L2.

**L2 Utilization Analysis** — Runs the write-back hierarchy across three L2 configurations (8-way, fully associative, direct mapped) and reports L2 utilization as a fraction of total capacity used.

## Trace Format

Each line in a trace file contains an operation and a hex address:

```
L 0x1234abcd
S 0x5678efff
```

`L` = load, `S` = store.