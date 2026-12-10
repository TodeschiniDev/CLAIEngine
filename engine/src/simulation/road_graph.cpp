// The street map: each road cut at its junctions into stretches; the shortest way by Dijkstra.
#include "road_graph.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>

RoadGraph road_graph(const RoadNetwork& n) {
    RoadGraph g;
    for (const RoadJunction& j : n.junctions) g.nodes.push_back({j.x, j.z, true});
    for (size_t r = 0; r < n.roads.size(); r++) {
        const RoadShape& s = n.roads[r];
        if (s.x.size() < 2) continue;
        std::vector<std::pair<size_t, size_t>> stops;  // (sample, node) along the road
        for (size_t j = 0; j < n.junctions.size(); j++)
            for (auto [road, k] : n.junctions[j].on)
                if (road == r) stops.push_back({k, j});
        const size_t at_junctions = stops.size();
        for (size_t end : {size_t(0), s.x.size() - 1}) {  // an end that is not at a junction is a node of its own
            if (s.closed) break;  // a loop has no ends
            const bool joined = std::any_of(stops.begin(), stops.begin() + long(at_junctions), [&](auto& st) {
                const RoadJunction& j = n.junctions[st.second];
                return std::hypot(s.x[end] - j.x, s.z[end] - j.z) <= j.reach + 1;
            });
            if (!joined) stops.push_back({end, g.nodes.size()}), g.nodes.push_back({s.x[end], s.z[end], false});
        }
        std::sort(stops.begin(), stops.end());
        auto walk = [&](size_t from, size_t to) {  // meters along the road from sample to sample
            double length = 0;
            for (size_t k = from; k < to; k++) length += std::hypot(s.x[k + 1] - s.x[k], s.z[k + 1] - s.z[k]);
            return length;
        };
        for (size_t i = 0; i + 1 < stops.size(); i++)
            if (stops[i].second != stops[i + 1].second)
                g.edges.push_back({stops[i].second, stops[i + 1].second, r, walk(stops[i].first, stops[i + 1].first)});
        if (s.closed && stops.size() >= 2 && stops.back().second != stops.front().second)  // around the loop's seam
            g.edges.push_back({stops.back().second, stops.front().second, r, walk(stops.back().first, s.x.size() - 1) + walk(0, stops.front().first)});
    }
    return g;
}

size_t road_nearest_node(const RoadGraph& g, double x, double z) {
    size_t best = 0;
    for (size_t i = 1; i < g.nodes.size(); i++)
        if (std::hypot(g.nodes[i].x - x, g.nodes[i].z - z) < std::hypot(g.nodes[best].x - x, g.nodes[best].z - z)) best = i;
    return best;
}

std::vector<size_t> road_route(const RoadGraph& g, size_t from, size_t to) {
    if (from >= g.nodes.size() || to >= g.nodes.size()) return {};
    std::vector<double> dist(g.nodes.size(), 1e300);
    std::vector<size_t> back(g.nodes.size(), size_t(-1));
    using Item = std::pair<double, size_t>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
    dist[from] = 0, open.push({0, from});
    while (!open.empty()) {
        auto [d, at] = open.top();
        open.pop();
        if (d > dist[at]) continue;
        if (at == to) break;
        for (const RoadGraph::Edge& e : g.edges) {
            if (e.a != at && e.b != at) continue;
            const size_t next = e.a == at ? e.b : e.a;
            if (d + e.length < dist[next]) dist[next] = d + e.length, back[next] = at, open.push({dist[next], next});
        }
    }
    if (dist[to] >= 1e300) return {};
    std::vector<size_t> way{to};
    while (way.back() != from) way.push_back(back[way.back()]);
    std::reverse(way.begin(), way.end());
    return way;
}
