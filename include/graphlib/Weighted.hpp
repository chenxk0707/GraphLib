#pragma once
#include "Euler.hpp"
#include "Shortest.hpp"
#include "Perfect.hpp"

namespace graphlib {
struct SpanningTree {
    List edges;
    Weight weight = 0;

    void take(const Graph &g, int i) {
        edges.push_back(i);
        weight = Common().plusCost(weight, g.edge(i).w);
    }

    void validate(const Graph &g) const {
        Common().require(g.order() == 0 || int(edges.size()) == g.order() - 1, "disconnected graph");
    }
};

struct PrimNode {
    Weight d;
    int id = -1;
    bool visited = false;
};

class Prim {
private:
    SpanningTree scan(const Graph &g, bool maximum) {
        int n = g.order();
        std::vector<PrimNode> p(n);
        for (int i = 0; i < n; i++) {
            p[i].d = maximum ? -INF : INF;
        }
        SpanningTree answer;
        for (int k = 0; k < n; k++) {
            int r = -1;
            for (int i = 0; i < n; i++) {
                if (p[i].visited) {
                    continue;
                }
                if (r == -1 || (maximum ? p[i].d > p[r].d : p[i].d < p[r].d)) {
                    r = i;
                }
            }
            p[r].visited = true;
            if (k > 0) {
                Common().require(p[r].id >= 0, "disconnected graph");
                answer.take(g, p[r].id);
            }
            for (int id : g.incident(r)) {
                Edge e = g.edge(id);
                int i = e.other(r);
                if (!p[i].visited && (maximum ? e.w > p[i].d : e.w < p[i].d)) {
                    p[i].d = e.w;
                    p[i].id = id;
                }
            }
        }
        return answer;
    }

    void visit(const Graph &g, int u, List &seen, MinHeap &heap) {
        seen[u] = 1;
        for (int id : g.incident(u)) {
            Edge e = g.edge(id);
            if (!seen[e.other(u)]) {
                heap.push({e.w, id});
            }
        }
    }

public:
    SpanningTree maximum(const Graph &g) {
        g.undirected();
        return scan(g, true);
    }

    SpanningTree run(const Graph &g) {
        g.undirected();
        if (g.storage()) {
            return scan(g, false);
        }
        SpanningTree r;
        List seen(g.order());
        MinHeap heap;
        if (g.order()) {
            visit(g, 0, seen, heap);
        }
        while (!heap.empty()) {
            int id = heap.top().second;
            heap.pop();
            Edge e = g.edge(id);
            if (seen[e.u] && seen[e.v]) {
                continue;
            }
            r.take(g, id);
            int v = seen[e.u] ? e.v : e.u;
            visit(g, v, seen, heap);
        }
        r.validate(g);
        return r;
    }
};

class Kruskal {
public:
    SpanningTree run(const Graph &g) {
        g.undirected();
        DisjointSet sets(g.order());
        SpanningTree r;
        std::vector<HeapEntry> sorted;
        for (int id = 0; id < g.size(); id++) {
            sorted.push_back({g.edge(id).w, id});
        }
        std::sort(sorted.begin(), sorted.end());
        for (std::size_t i = 0; i < sorted.size(); i++) {
            int id = sorted[i].second;
            Edge e = g.edge(id);
            if (sets.merge(e.u, e.v)) {
                r.take(g, id);
            }
        }
        r.validate(g);
        return r;
    }
};

struct PostmanRoute {
    Weight cost;
    Trail tour;
};

class EdmondsJohnson {
public:
    PostmanRoute run(const Graph &g) {
        g.undirected();
        DFS dfs;
        Common().require(g.order() > 0 && dfs.connected(g), "connected graph required");
        List odd;
        for (int u = 0; u < g.order(); u++) {
            if (g.degree(u) % 2) {
                odd.push_back(u);
            }
        }
        int k = int(odd.size());
        Graph expanded = g;
        List ids = Common().range(g.size());
        Weight total = 0;
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            Common().require(e.w >= 0, "negative edge");
            total = Common().plusCost(total, e.w);
        }
        Matrix w(k, Costs(k));
        std::vector<Paths> from;
        Dijkstra dijkstra;
        for (int i = 0; i < k; i++) {
            from.push_back(dijkstra.run(g, odd[i]));
            for (int j = 0; j < k; j++) {
                w[i][j] = from.back().distance[odd[j]];
            }
        }
        MinWeightPerfect matching;
        Pairing pairs = matching.run(w);
        for (Pair p : pairs.pairs) {
            int i = p.first;
            int j = p.second;
            for (int v = odd[j]; v != odd[i]; v = from[i].parent[v]) {
                int id = from[i].edge[v];
                Edge e = g.edge(id);
                expanded.addEdge(e.u, e.v, e.w);
                ids.push_back(id);
            }
        }
        PostmanRoute result;
        result.cost = Common().plusCost(total, pairs.cost);
        Hierholzer euler;
        result.tour = euler.run(expanded);
        for (int i = 0; i < int(result.tour.edges.size()); i++) {
            int id = result.tour.edges[i];
            result.tour.edges[i] = ids[id];
        }
        return result;
    }
};
}
