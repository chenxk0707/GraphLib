#pragma once
#include "Matching.hpp"

namespace graphlib {
struct FlowResult {
    Weight value = 0, cut = 0;
    Costs flow;
    List sourceSide;
    Graph residual;
};

struct ResidualArc {
    int to, rev;
    Weight free;
};

class ResidualNetwork {
private:
    const Graph &g;
    List index;

public:
    std::vector<std::vector<ResidualArc>> p;

    ResidualNetwork(const Graph &graph, int s, int t) : g(graph), index(g.size(), -1), p(g.order()) {
        g.check(s);
        g.check(t);
        Common().require(g.directed() && s != t, "need directed network and distinct terminals");
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            Common().require(e.w >= 0, "negative capacity");
            if (e.u == e.v) {
                continue;
            }
            int x = int(p[e.u].size()), y = int(p[e.v].size());
            index[i] = x;
            p[e.u].push_back({e.v, y, e.w});
            p[e.v].push_back({e.u, x, 0});
        }
    }

    void push(int u, int i, Weight f) {
        int v = p[u][i].to;
        int j = p[u][i].rev;
        p[u][i].free -= f;
        p[v][j].free += f;
    }

    FlowResult result(Weight value, const List &seen) const {
        FlowResult r;
        r.value = value;
        r.residual = Graph(g.order(), true);
        for (int u = 0; u < g.order(); u++) {
            r.sourceSide.push_back(seen[u] != 0);
            for (ResidualArc e : p[u]) {
                if (e.free) {
                    r.residual.addEdge(u, e.to, e.free);
                }
            }
        }
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            r.flow.push_back(index[i] < 0 ? 0 : e.w - p[e.u][index[i]].free);
            if (seen[e.u] && !seen[e.v]) {
                r.cut = Common().plusCost(r.cut, e.w);
            }
        }
        return r;
    }
};

class Dinic {
private:
    List d, next;
    int t;

    bool bfs(const ResidualNetwork &network, int s) {
        std::fill(d.begin(), d.end(), 0);
        std::fill(next.begin(), next.end(), 0);
        List q = {s};
        int head = 0;
        d[s] = 1;
        while (head < int(q.size())) {
            int r = q[head++];
            for (ResidualArc e : network.p[r]) {
                int v = e.to;
                if (d[v] == 0 && e.free > 0) {
                    d[v] = d[r] + 1;
                    q.push_back(v);
                }
            }
        }
        return d[t] != 0;
    }

    Weight dfs(ResidualNetwork &network, int r, Weight flow) {
        if (r == t) {
            return flow;
        }
        while (next[r] < int(network.p[r].size())) {
            ResidualArc e = network.p[r][next[r]];
            int v = e.to;
            if (e.free > 0 && d[v] == d[r] + 1) {
                Weight f = dfs(network, v, std::min(flow, e.free));
                if (f > 0) {
                    network.push(r, next[r], f);
                    return f;
                }
            }
            next[r]++;
        }
        return 0;
    }

public:
    FlowResult run(const Graph &g, int s, int sink) {
        ResidualNetwork network(g, s, sink);
        t = sink;
        d.resize(g.order());
        next.resize(g.order());
        Weight answer = 0;
        while (bfs(network, s)) {
            while (true) {
                Weight f = dfs(network, s, INF);
                if (f == 0) {
                    break;
                }
                answer = Common().plusCost(answer, f);
            }
        }
        return network.result(answer, d);
    }
};

class FordFulkerson {
private:
    Weight augment(ResidualNetwork &network, List &seen, int u, int t, Weight amount) {
        seen[u] = 1;
        if (u == t) {
            return amount;
        }
        for (int i = 0; i < int(network.p[u].size()); i++) {
            ResidualArc e = network.p[u][i];
            if (e.free && !seen[e.to]) {
                Weight f = augment(network, seen, e.to, t, std::min(amount, e.free));
                if (f) {
                    network.push(u, i, f);
                    return f;
                }
            }
        }
        return 0;
    }

public:
    FlowResult run(const Graph &g, int s, int t) {
        ResidualNetwork network(g, s, t);
        List seen(g.order());
        Weight answer = 0;
        while (true) {
            std::fill(seen.begin(), seen.end(), 0);
            Weight f = augment(network, seen, s, t, INF);
            if (!f) {
                return network.result(answer, seen);
            }
            answer = Common().plusCost(answer, f);
        }
    }

    FlowResult multi(const Graph &g, const List &sources, const List &sinks) {
        Common().require(!sources.empty() && !sinks.empty(), "empty terminals");
        Graph h = g;
        int s = h.addVertex(), t = h.addVertex();
        List used(g.order());
        Weight cap = 0;
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            Common().require(e.w >= 0, "negative capacity");
            cap = Common().plusCost(cap, e.w);
        }
        for (int u : sources) {
            g.check(u);
            Common().require(!used[u], "duplicate terminal");
            used[u] = 1;
            h.addEdge(s, u, cap);
        }
        for (int v : sinks) {
            g.check(v);
            Common().require(!used[v], "duplicate terminal");
            used[v] = 1;
            h.addEdge(v, t, cap);
        }
        return run(h, s, t);
    }

    Matching bipartite(const Graph &g) {
        return bipartite(Bipartition(g));
    }

    Matching bipartite(const Bipartition &b) {
        const Graph &g = b.graph;
        b.check();
        int n = g.order();
        Graph h(n + 2, true);
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            if (b.side[e.u]) {
                std::swap(e.u, e.v);
            }
            h.addEdge(e.u, e.v);
        }
        for (int u = 0; u < n; u++) {
            if (b.side[u]) {
                h.addEdge(u, n + 1);
            } else {
                h.addEdge(n, u);
            }
        }
        FlowResult f = run(h, n, n + 1);
        Matching m(n);
        for (int i = 0; i < g.size(); i++) {
            if (f.flow[i]) {
                m.pair(g.edge(i).u, g.edge(i).v);
            }
        }
        return m;
    }
};

class Connectivity {
public:
    int disjoint(const Graph &g, int s, int t, bool vertex) {
        g.undirected();
        g.check(s);
        g.check(t);
        Common().require(s != t, "identical terminals");
        int n = g.order();
        Graph h(vertex ? 2 * n : n, true);
        if (vertex) {
            for (int i = 0; i < n; i++) {
                h.addEdge(i, i + n);
            }
        }
        int offset = vertex ? n : 0;
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            if (e.u != e.v) {
                h.addEdge(e.u + offset, e.v);
                h.addEdge(e.v + offset, e.u);
            }
        }
        FordFulkerson solver;
        FlowResult result = solver.run(h, s + offset, t);
        return int(result.value);
    }

    int edge(const Graph &g) {
        g.undirected();
        if (g.order() < 2) {
            return 0;
        }
        int best = g.size();
        for (int v = 1; v < g.order(); v++) {
            best = std::min(best, disjoint(g, 0, v, false));
        }
        return best;
    }

    int vertex(const Graph &g) {
        g.undirected();
        int best = std::max(0, g.order() - 1);
        for (int u = 0; u < g.order(); u++) {
            for (int v = 0; v < u; v++) {
                if (!g.adjacent(u, v)) {
                    best = std::min(best, disjoint(g, u, v, true));
                }
            }
        }
        return best;
    }
};
}
