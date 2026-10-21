# Architecture

pathos started as an interactive routing and multi-stop tour (TSP) visualizer on real OpenStreetMap
roads (BFS, Dijkstra, A\*, nearest neighbour + 2-opt). **Pathos 2.0** turns it into an adaptive,
uncertainty-aware urban mobility optimiser: time-dependent traffic, random travel times, road
closures and accidents, multi-vehicle routing with time windows and capacities, and a rolling-horizon
simulator that compares replanning strategies.

This document describes the system **as implemented**; architectural evolution notes are listed in
section 15. Measured results are in [`docs/RESULTS.md`](docs/RESULTS.md).

## 1. System overview

```mermaid
flowchart LR
    OSM["OpenStreetMap"] --> PREP["scripts/prepare_graph.py<br/>OSMnx + Pandas"]
    PREP -->|"data/processed/*.graph"| ENGINE
    PREP -->|"same file"| STORE

    subgraph BROWSER["Browser — React + Vite + Leaflet"]
        UI1["Routes · Tour<br/>(search race, TSP)"]
        UI2["Reliability · Disruption · Fleet<br/>(traffic map, replay)"]
    end

    subgraph API["backend/ — FastAPI"]
        ROUTES["/api/v1 routes<br/>Pydantic validation"]
        STORE["GraphStore<br/>coords, road shapes,<br/>grid index, SCC"]
        ADAPTER["EngineClient<br/>subprocess adapter"]
        ROUTES --> STORE
        ROUTES --> ADAPTER
    end

    subgraph CPP["engine/ — C++17"]
        CMD["pathos_engine serve<br/>text + JSON commands"]
        S1["Static: BFS · Dijkstra · A* · TSP"]
        S2["Traffic model · time-dependent<br/>Dijkstra/A* · reliability routing · local repair"]
        S3["Fleet: time-bucketed matrices ·<br/>insertion · ALNS · rolling-horizon simulator"]
        CMD --> S1
        CMD --> S2
        S2 --> S3
    end

    EXP["experiments/run_experiments.py<br/>E1–E7, optimality gap"] -->|"bench command"| CMD
    UI1 & UI2 -->|"JSON over HTTP"| ROUTES
    ADAPTER -->|"one command per line (stdin)"| CMD
    CMD -->|"one JSON object per line (stdout)"| ADAPTER
```

| Layer | Location | Responsibility |
|---|---|---|
| Data preparation | `scripts/` | Download roads with OSMnx, keep one-way restrictions, add length + free-flow travel time, assign compact IDs, export the graph file |
| Routing engine | `engine/` | Directed graph as an adjacency list; static algorithms; **traffic model, disruptions, time-dependent and uncertainty-aware routing, incremental repair, VRPTW/ALNS, replanning simulator, benchmarks** |
| API | `backend/` | Validate requests, snap coordinates to road nodes, call the engine, turn node IDs into GeoJSON geometry and timed trajectories, report errors |
| Frontend | `frontend/` | Map, point selection, five tabs (Routes, Tour, Reliability, Disruption, Fleet), congestion overlay, fleet replay |
| Experiments | `experiments/` | Reproducible runs of E1–E7 and the optimality gap; raw CSV/JSON + `docs/RESULTS.md` |

**Design rule:** all graph and optimisation algorithms run in C++. Python only validates, snaps and
formats; React only displays. The frontend never re-implements routing.

## 2. Mathematical model (as implemented)

| Problem statement | In the code |
|---|---|
| Time-dependent graph `G(t) = (V, E, W(t))` | `Graph` (static topology, free-flow length and time per edge) + `TrafficModel` + `Disruptions`; an edge time is a function of the entry time |
| Edge time `T_e(t, ω)` | `tau_e(t) = free_e · congestion_e(t) · incident_e(t)`; scenario ω multiplies it by a lognormal factor with mean 1 (section 4) |
| Road closure = unavailable edge | A closure is an interval in which the edge cannot be *entered*; the vehicle waits at its tail until it reopens (FIFO preserved) |
| Chance constraint `P(T ≤ D) ≥ 1 − α` | Estimated on `M` shared scenarios; the reliability-constrained route is the fastest candidate that satisfies it (section 5) |
| Multi-objective `J` | `J = w_time·time + w_dist·dist + w_energy·kWh + w_late·lateness + w_risk·risk (+ w_wait·wait + vehicle fixed cost + unassigned penalty)` |
| Replanning objective `J_replan = C_new + β C_disruption + γ C_comp` | Route cost + `β ·` *schedule disruption* (moved / reordered stops) inside the ALNS objective; computation cost `γ` is **measured** (replanning latency) rather than folded into the objective |
| VRP / VRPTW constraints | Capacity, hard time windows (soft with `max_late_s`), service times, shift end, return to depot, road accessibility (closures, one-way) |

**Fleet model ("pick-up and return"):** each request must be visited by one vehicle inside its time
window, adds `demand` to the vehicle's load (≤ capacity), takes `service_s`, and every vehicle must
be back at its depot before its shift ends. Requests that cannot be served feasibly stay
*unassigned* and cost `unassigned_penalty`.

**Energy and risk** are simple proxies, not vehicle-physics models: energy = distance × 0.15 kWh/km
× (1 + 0.6 × load / capacity); risk of a stop = clamp(1 − slack / 300 s, 0, 1), where slack is the
time left before the window closes.

## 3. Request lifecycle

Classic route comparison (unchanged):

```mermaid
sequenceDiagram
    participant U as User
    participant R as React / Leaflet
    participant F as FastAPI
    participant G as GraphStore
    participant E as C++ engine
    U->>R: click A, click B
    R->>F: POST /api/v1/routes/compare {source, destination, algorithms, weight}
    F->>G: nearest(lat, lon) for A and B (422 if > 750 m from a road)
    loop for each algorithm
        F->>E: "route astar distance 4839 2631 1"
        E-->>F: {status, cost, path[], expanded_nodes, duration_ms, trace[]}
    end
    F->>G: path → GeoJSON LineString, trace → segments
    F-->>R: RouteResponse
    R->>R: replay traces as a race, then draw routes + metrics
```

A Pathos 2.0 fleet simulation:

```mermaid
sequenceDiagram
    participant R as React (Fleet tab)
    participant F as FastAPI
    participant E as C++ engine
    R->>F: POST /api/v1/fleet/simulate {generate | custom, strategies, kappa, beta, ...}
    F->>F: snap depot/stops (custom) and build the engine request
    F->>E: {"cmd":"fleet", ...}  (one JSON line)
    Note over E: generate world → for each strategy:<br/>initial plan, then events in time order:<br/>advance vehicles → replan → install legs
    E-->>F: metrics, replanning log, request outcomes, vehicle trajectories (node ids + times)
    F->>F: node ids → [lon, lat, t] points along the real road shapes
    F-->>R: FleetResponse
    R->>R: replay: vehicles move, requests turn green/orange/red, closures appear and expire
```
