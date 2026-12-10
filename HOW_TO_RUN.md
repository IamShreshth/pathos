# How to Run `pathos.exe`

## 1. Prerequisites

| Tool | Requirement | Check Command |
|---|---|---|
| C++ compiler | C++17 (`clang++` or `g++`) | `c++ --version` |
| Python | **3.10 – 3.12** (required by `osmnx`) | `python3.12 --version` |
| Node.js + npm | 18 or newer | `node --version` |
| CMake *(optional)* | Used if installed; `engine/build.sh` falls back to `c++` | `cmake --version` |

On macOS (Homebrew):

```bash
xcode-select --install
brew install python@3.12 node
```

On Ubuntu / Debian (or WSL):

```bash
sudo apt install build-essential python3.12 python3.12-venv nodejs npm
```

---

## 2. One-Command Start

From the repository root:

```bash
PYTHON=python3.12 ./run.sh
```

Then open **[http://localhost:8000](http://localhost:8000)**.

`./run.sh` automatically:
1. Builds the C++17 engine (`engine/build.sh`) and runs `engine/build/pathos_tests`
2. Creates `.venv` and installs `backend/requirements.txt`
3. Verifies a `.graph` file exists under `data/processed/` (downloads Jaipur or generates `demo-v1` offline if missing)
4. Builds `frontend/dist` (`npm install && npm run build`)
5. Starts FastAPI + static frontend on `http://127.0.0.1:8000` (API docs at `/docs`)

Stop the server anytime with `Ctrl + C`.

---

## 3. Step-by-Step Setup

If you prefer running each step manually:

```bash
# 1. Build and test the C++ engine
engine/build.sh
engine/build/pathos_tests

# 2. Create the Python environment
python3.12 -m venv .venv
.venv/bin/pip install -r backend/requirements.txt

# 3. Build the frontend
cd frontend
npm install
npm run build
cd ..

# 4. Start the backend server (also serves frontend/dist)
.venv/bin/uvicorn app.main:app --app-dir backend --port 8000
```

### Development Mode (Hot Reload)

Run the API and Vite dev server in separate terminals:

```bash
# Terminal 1: FastAPI backend
.venv/bin/uvicorn app.main:app --app-dir backend --port 8000 --reload

# Terminal 2: Vite frontend (proxies /api to :8000)
cd frontend && npm run dev
```

Open **[http://localhost:5173](http://localhost:5173)**.

---

## 4. Preparing & Selecting Road Graphs

Pre-built graphs are already included in `data/processed/` (`jaipur-v1.graph`, `demo-v1.graph`, `area_27.2106_77.4978_3000m.graph`). To generate new maps:

```bash
# Download 3 km around central Jaipur
.venv/bin/python scripts/prepare_graph.py

# Download any named place (geocoded via Nominatim)
.venv/bin/python scripts/prepare_graph.py --place "Bharatpur, Rajasthan, India" --name bharatpur-v1

# Download 5 km around custom coordinates
.venv/bin/python scripts/prepare_graph.py --point 27.21063,77.49784 --dist 5000 --name my-area

# Offline synthetic city grid (no internet required)
.venv/bin/python scripts/make_demo_graph.py
```

Launch with a specific graph:

```bash
PATHOS_GRAPH=data/processed/bharatpur-v1.graph ./run.sh
```

---

## 5. Configuration Environment Variables

| Variable | Default | Purpose |
|---|---|---|
| `PATHOS_GRAPH` | `data/processed/jaipur-v1.graph` | Graph loaded on startup |
| `PATHOS_ENGINE` | `engine/build/pathos_engine` | Path to compiled C++ engine binary |
| `PATHOS_MAX_AREA_RADIUS_M` | `8000` | Maximum radius (m) for live OSM area downloads |
| `PATHOS_MAX_TOUR_STOPS` | `25` | Stop limit for multi-stop TSP tours |
| `PATHOS_MAX_SNAP_M` | `750` | Maximum click-to-road snap radius (m) |
| `PATHOS_SNAP_MAIN_COMPONENT` | `1` | Snap only to the largest strongly connected component |
| `PATHOS_FLEET_TIMEOUT_S` | `180` | Timeout (s) for fleet simulations |
| `PATHOS_MAX_FLEET_REQUESTS` | `120` | Request cap per fleet simulation |
| `PATHOS_MAX_FLEET_VEHICLES` | `20` | Vehicle cap per fleet simulation |
| `PORT` | `8000` | Server port used by `./run.sh` |

---

## 6. Running Tests & Benchmarks

```bash
# C++ unit & invariant tests (736,139 checks)
engine/build/pathos_tests

# Backend FastAPI + engine integration tests (21 tests)
cd backend && ../.venv/bin/pytest

# Frontend TypeScript check & production build
cd frontend && npm run build

# Reproducible experiments (outputs to experiments/results/ and docs/RESULTS.md)
python3 experiments/run_experiments.py --quick       # fast 3-seed run
python3 experiments/run_experiments.py --seeds 10    # full 10-seed study
```

---

## 7. Troubleshooting

- **`address already in use`:** Another instance is running on `:8000`. Stop it or run `PORT=8001 ./run.sh`.
- **`Cannot reach the pathos server`:** Start the FastAPI server before loading the frontend.
- **`pip install` fails on `osmnx` / `shapely`:** Ensure Python `3.10–3.12` is used: `rm -rf .venv && PYTHON=python3.12 ./run.sh`.
- **`npm` / `node` library load error on macOS:** Run `brew reinstall node`.
- **Changes not visible in browser:** Rebuild `frontend` (`cd frontend && npm run build`) and restart the server.
