#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
${CXX:-c++} -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude src/graph.cpp src/path.cpp src/bfs.cpp src/dijkstra.cpp src/astar.cpp src/tsp.cpp src/commands.cpp src/main.cpp -o build/pathos_engine
