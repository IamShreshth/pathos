# pathos.exe

> Adaptive urban routing, reliability-aware pathfinding, and multi-vehicle fleet optimisation on real OpenStreetMap roads.

[![C++17](https://img.shields.io/badge/C%2B%2B17-Core%20Engine-00599C?style=flat-square&logo=cplusplus&logoColor=white)](engine/)
[![FastAPI](https://img.shields.io/badge/FastAPI-Backend-009688?style=flat-square&logo=fastapi&logoColor=white)](backend/)
[![React](https://img.shields.io/badge/React%20%2B%20Leaflet-Frontend-61DAFB?style=flat-square&logo=react&logoColor=black)](frontend/)
[![OpenStreetMap](https://img.shields.io/badge/OpenStreetMap-Road%20Data-7EBC6F?style=flat-square&logo=openstreetmap&logoColor=white)](scripts/prepare_graph.py)
[![License: MIT](https://img.shields.io/badge/License-MIT-f59e0b?style=flat-square)](LICENSE)

---

## Summary

**pathos.exe** is an end-to-end urban routing and fleet optimisation system built over real OpenStreetMap road networks. It compares classic pathfinding algorithms (BFS, Dijkstra, A\*) and multi-stop TSP tours, then extends routing to handle time-dependent congestion, stochastic travel times, unexpected road closures or accidents, and multi-vehicle delivery fleets with time windows and capacities.

---

## What Is Used

- **C++17 (`engine/`)** — Dependency-free algorithmic core for graph storage, shortest-path search, Monte Carlo evaluation, local route repair, ALNS fleet optimisation, and rolling-horizon simulation.
- **Python & FastAPI (`backend/`, `scripts/`)** — Request validation, Kosaraju strongly-connected-component snapping, OSMnx + Pandas road-network extraction, and a persistent subprocess IPC bridge to the C++ engine.
- **React, TypeScript, Vite & Leaflet (`frontend/`)** — Interactive map UI with live search-frontier races, congestion overlays, disruption inspection, and animated multi-vehicle replay.
- **OpenStreetMap** — Real directed road topologies with lengths, speed limits, road shapes, and one-way restrictions.

---

## How It Is Done

1. **Road Graph Extraction:** Python (`scripts/prepare_graph.py`) pulls road networks via OSMnx, preserves one-way constraints and geometry, assigns compact `0..N-1` node IDs, and exports versioned `.graph` files.
2. **Core & Time-Dependent Search:** The C++17 engine models directed adjacency lists and runs BFS, Dijkstra, Haversine-guided A\*, Nearest Neighbour + asymmetric 2-opt, and exact Held–Karp (`k ≤ 12`), plus FIFO-correct earliest-arrival Dijkstra/A\* over daily congestion curves.
3. **Uncertainty & Disruptions:** Edge variability is modelled with correlated lognormal scenarios; reliability-constrained routing selects the fastest candidate meeting `P(T ≤ deadline) ≥ 1 − α`, while mid-trip closures and slowdowns trigger local splice repair.
4. **Fleet Simulation & Selective Replanning:** Multi-vehicle routing with time windows and capacities (VRPTW) is solved using cheapest insertion + Adaptive Large Neighbourhood Search (ALNS) and executed in a rolling-horizon simulator comparing **Static**, **Greedy Repair**, **Full Recompute**, and **Selective** replanning.

---

## Use & Benefits

- **Real-World Routing Insights:** Visualises how BFS (minimum hops), Dijkstra, and heuristic-guided A\* behave on actual irregular city streets rather than toy grids.
- **Deadline Reliability:** Moves beyond optimistic average ETAs by quantifying `P(on time)`, 95th-percentile arrival times, and safety buffers (`κ`).
- **Operational Disruption Handling:** Lets dispatchers and planners test how single vehicles and multi-vehicle fleets respond when roads close mid-shift or late requests arrive.
- **Fast & Self-Contained:** Sub-millisecond point-to-point queries (`0.15–0.25 ms` on 4k–7k node maps), zero external C++ dependencies, one-command launch (`./run.sh`), and reproducible seeded benchmarks ([`docs/RESULTS.md`](docs/RESULTS.md)).

---

## Why It Is Better

- **Higher Reliability Than Static & Greedy Routing:** In multi-vehicle disruption benchmarks (`E4`), **Selective** replanning achieves **96–97% on-time delivery** compared to **86%** for static routing and **92%** for greedy path repair.
- **7–9× Less Schedule Disruption Than Full Recomputation:** Selective replanning matches full recomputation on delivery reliability while causing **7–9× fewer stop reassignments/reorderings** and cutting replanning compute latency by **~20%**.
- **Risk-Aware Fleet Buffers:** Adding a `κ = 1–2` travel-time safety buffer raises worst-5%-of-days fleet on-time rates from **94–95%** to **98–100%** for only **~5%** extra distance.
- **Near-Optimal Solver Quality:** ALNS stays within **~1.5%** of brute force on small instances and **0.5–0.7%** of a `10×` longer reference run on 40-request instances (vs **28–32%** worse with regret insertion alone).
- **Verified Correctness:** Backed by **736,139** C++ unit checks (ASan + UBSan clean) and **21** FastAPI integration tests, with detailed design docs in [`Architecture.md`](Architecture.md).

---

**Author:** [Shreshth Dhimole](https://github.com/IamShreshth) · **License:** [MIT](LICENSE)
