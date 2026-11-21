// Time-dependent and uncertainty-aware point-to-point routing, plus
// incremental route repair after a disruption.
#pragma once

#include <string>
#include <vector>

#include "pathos/traffic.hpp"
#include "pathos/types.hpp"

namespace pathos {

// A route as nodes plus, for every hop, the index of the edge inside the tail
// node's adjacency list (so parallel edges stay distinguishable).
struct Path {
    std::vector<NodeId> nodes;
    std::vector<int> ks;
    bool empty() const { return nodes.empty(); }
    std::size_t edges() const { return ks.size(); }
};

struct TdQuery {
    NodeId source = kNoNode;
    double depart = 0.0;
    EvalMode mode;
    NodeId target = kNoNode;                       // stop once settled (kNoNode: no single target)
    const std::vector<NodeId>* targets = nullptr;  // stop once all are settled
    bool astar = false;                            // needs a single target; ignored for scenario mode
    bool trace = false;
    std::size_t max_trace = 400000;
};

struct TdSearch {
    std::vector<double> arr;  // earliest arrival time at each node (kInf = not reached)
    std::vector<NodeId> parent;
    std::vector<int> pk;      // edge index inside parent's adjacency list
    std::size_t expanded = 0;
    std::vector<SearchEvent> trace;
    bool trace_truncated = false;
};

// Earliest-arrival search on the time-dependent network (Dijkstra, or A* with a
// free-flow straight-line bound). Correct because edge times are FIFO.
void td_search(const Net& net, const TdQuery& q, TdSearch& out);

Path extract_path(const TdSearch& s, NodeId source, NodeId target);

struct TdResult {
    bool found = false;
    double depart = 0.0;
    double arrival = kInf;
    double travel_s = kInf;
    double distance_m = 0.0;
    Path path;
    std::size_t expanded = 0;
    double duration_ms = 0.0;
    std::vector<SearchEvent> trace;
    bool trace_truncated = false;
};

TdResult td_route(const Net& net, NodeId source, NodeId target, double depart, const EvalMode& mode,
                  bool astar = true, bool trace = false);

// Arrival time after driving nodes[from_idx..] of `p`, starting at time t.
double walk_path(const Net& net, const Path& p, std::size_t from_idx, double t, const EvalMode& mode);
double path_length_m(const Graph& g, const Path& p);
// Index of the cheapest edge u -> v, or -1.
int find_edge(const Graph& g, NodeId u, NodeId v);
Path path_from_nodes(const Graph& g, const std::vector<NodeId>& nodes);

}  // namespace pathos
