#include "pathos/tdroute.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <queue>
#include <unordered_set>

namespace pathos {

namespace {
using Clock = std::chrono::steady_clock;
double ms_since(Clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
}
struct QItem {
    double key;
    NodeId node;
    bool operator>(const QItem& o) const { return key > o.key; }
};
}  // namespace

int find_edge(const Graph& g, NodeId u, NodeId v) {
    int best = -1;
    const auto& adj = g.neighbors(u);
    for (std::size_t k = 0; k < adj.size(); ++k)
        if (adj[k].to == v && (best < 0 || adj[k].time_s < adj[static_cast<std::size_t>(best)].time_s))
            best = static_cast<int>(k);
    return best;
}

Path path_from_nodes(const Graph& g, const std::vector<NodeId>& nodes) {
    Path p;
    p.nodes = nodes;
    for (std::size_t i = 0; i + 1 < nodes.size(); ++i) p.ks.push_back(find_edge(g, nodes[i], nodes[i + 1]));
    return p;
}

void td_search(const Net& net, const TdQuery& q, TdSearch& out) {
    const Graph& g = *net.g;
    const std::size_t n = g.node_count();
    out.arr.assign(n, kInf);
    out.parent.assign(n, kNoNode);
    out.pk.assign(n, -1);
    out.expanded = 0;
    out.trace.clear();
    out.trace_truncated = false;

    // A* needs a lower bound; scenario times can be shorter than the mean, so they use plain Dijkstra.
    const bool use_astar = q.astar && q.target != kNoNode && q.mode.scenario < 0;
    auto h = [&](NodeId u) { return use_astar ? g.heuristic(u, q.target, Weight::Time) : 0.0; };

    std::vector<char> settled(n, 0), is_target;
    std::size_t remaining = 0;
    if (q.targets) {
        is_target.assign(n, 0);
        for (NodeId t : *q.targets)
            if (!is_target[static_cast<std::size_t>(t)]) { is_target[static_cast<std::size_t>(t)] = 1; ++remaining; }
    }

    std::priority_queue<QItem, std::vector<QItem>, std::greater<QItem>> pq;
    out.arr[static_cast<std::size_t>(q.source)] = q.depart;
    pq.push({q.depart + h(q.source), q.source});
    while (!pq.empty()) {
        const NodeId u = pq.top().node;
        pq.pop();
        if (settled[static_cast<std::size_t>(u)]) continue;
        settled[static_cast<std::size_t>(u)] = 1;
        ++out.expanded;
        if (q.trace) {
            if (out.trace.size() < q.max_trace) out.trace.push_back({u, out.parent[static_cast<std::size_t>(u)]});
            else out.trace_truncated = true;
        }
        if (u == q.target) break;
        if (q.targets && is_target[static_cast<std::size_t>(u)] && --remaining == 0) break;
        const double t = out.arr[static_cast<std::size_t>(u)];
        const auto& adj = g.neighbors(u);
        for (std::size_t k = 0; k < adj.size(); ++k) {
            const NodeId v = adj[k].to;
            if (settled[static_cast<std::size_t>(v)]) continue;
            const double a = net.arrive(u, static_cast<int>(k), t, q.mode);
            if (a < out.arr[static_cast<std::size_t>(v)]) {
                out.arr[static_cast<std::size_t>(v)] = a;
                out.parent[static_cast<std::size_t>(v)] = u;
                out.pk[static_cast<std::size_t>(v)] = static_cast<int>(k);
                pq.push({a + h(v), v});
            }
        }
    }
}

Path extract_path(const TdSearch& s, NodeId source, NodeId target) {
    Path p;
    if (s.arr[static_cast<std::size_t>(target)] == kInf) return p;
    for (NodeId v = target; v != kNoNode; v = s.parent[static_cast<std::size_t>(v)]) {
        p.nodes.push_back(v);
        if (v == source) break;
        p.ks.push_back(s.pk[static_cast<std::size_t>(v)]);
    }
    if (p.nodes.empty() || p.nodes.back() != source) return {};
    std::reverse(p.nodes.begin(), p.nodes.end());
    std::reverse(p.ks.begin(), p.ks.end());
    return p;
}

double path_length_m(const Graph& g, const Path& p) {
    double d = 0;
    for (std::size_t i = 0; i < p.ks.size(); ++i)
        d += g.neighbors(p.nodes[i])[static_cast<std::size_t>(p.ks[i])].length_m;
    return d;
}

double walk_path(const Net& net, const Path& p, std::size_t from_idx, double t, const EvalMode& mode) {
    for (std::size_t i = from_idx; i < p.ks.size(); ++i) {
        t = net.arrive(p.nodes[i], p.ks[i], t, mode);
        if (std::isinf(t)) return kInf;
    }
    return t;
}

TdResult td_route(const Net& net, NodeId source, NodeId target, double depart, const EvalMode& mode, bool astar,
                  bool trace) {
    const auto t0 = Clock::now();
    TdQuery q;
    q.source = source;
    q.target = target;
    q.depart = depart;
    q.mode = mode;
    q.astar = astar;
    q.trace = trace;
    TdSearch s;
    td_search(net, q, s);
    TdResult r;
    r.depart = depart;
    r.expanded = s.expanded;
    r.trace = std::move(s.trace);
    r.trace_truncated = s.trace_truncated;
    if (s.arr[static_cast<std::size_t>(target)] < kInf) {
        r.found = true;
        r.arrival = s.arr[static_cast<std::size_t>(target)];
        r.travel_s = r.arrival - depart;
        r.path = extract_path(s, source, target);
        r.distance_m = path_length_m(*net.g, r.path);
    }
    r.duration_ms = ms_since(t0);
    return r;
}

}  // namespace pathos
