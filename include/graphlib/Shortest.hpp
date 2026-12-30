#pragma once
#include "Graph.hpp"

namespace graphlib {
struct Paths {
    int source;
    Costs distance;
    List parent, edge;
    bool negativeCycle = false;

    Paths(const Graph &g, int s)
        : source(s), distance(g.order(), INF), parent(g.order(), -1), edge(g.order(), -1) {
        g.check(s);
        distance[s] = 0;
    }

    bool relax(int u, int v, int id, Weight w) {
        Weight d = Common().plusCost(distance[u], w);
        if (d >= distance[v]) {
            return false;
        }
        distance[v] = d;
        parent[v] = u;
        edge[v] = id;
        return true;
    }

    List path(int t) const {
        Common().require(!negativeCycle, "reachable negative cycle");
        return Common().restore(parent, source, t);
    }
};

class Dijkstra {
public:
    Paths run(const Graph &g, int s) const {
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            Common().require(e.w >= 0, "negative edge");
        }
        Paths result(g, s);
        MinHeap q;
        q.push({0, s});
        while (!q.empty()) {
            Weight d = q.top().first;
            int u = q.top().second;
            q.pop();
            if (d != result.distance[u]) {
                continue;
            }
            for (int id : g.incident(u)) {
                Edge e = g.edge(id);
                int v = e.other(u);
                if (result.relax(u, v, id, e.w)) {
                    q.push({result.distance[v], v});
                }
            }
        }
        return result;
    }
};

class BellmanFord {
public:
    Graph withSource(const Graph &g) const {
        Graph h(g.order() + 1, true);
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            h.addEdge(e.u, e.v, e.w);
            if (!g.directed()) {
                h.addEdge(e.v, e.u, e.w);
            }
        }
        for (int v = 0; v < g.order(); ++v) {
            h.addEdge(g.order(), v, 0);
        }
        return h;
    }

    Paths run(const Graph &g, int s) const {
        Paths result(g, s);
        for (int k = 0; k < g.order(); ++k) {
            bool changed = false;
            for (int i = 0; i < g.size(); i++) {
                Edge e = g.edge(i);
                if (result.relax(e.u, e.v, i, e.w)) {
                    changed = true;
                }
                if (!g.directed() && result.relax(e.v, e.u, i, e.w)) {
                    changed = true;
                }
            }
            if (!changed) {
                return result;
            }
        }
        result.negativeCycle = true;
        return result;
    }
};

class DAGShortestPath {
public:
    List topological(const Graph &g) const {
        Common().require(g.directed(), "directed graph required");
        List in(g.order()), order;
        for (int i = 0; i < g.order(); i++) {
            in[i] = g.inDegree(i);
            if (in[i] == 0) {
                order.push_back(i);
            }
        }
        for (std::size_t j = 0; j < order.size(); ++j) {
            for (int id : g.incident(order[j])) {
                int v = g.edge(id).v;
                in[v]--;
                if (in[v] == 0) {
                    order.push_back(v);
                }
            }
        }
        Common().require(int(order.size()) == g.order(), "directed cycle");
        return order;
    }

    Paths run(const Graph &g, int s) const {
        Paths result(g, s);
        for (int u : topological(g)) {
            for (int i : g.incident(u)) {
                Edge e = g.edge(i);
                result.relax(u, e.v, i, e.w);
            }
        }
        return result;
    }
};

class DifferenceConstraints {
    Graph system;

public:
    explicit DifferenceConstraints(int n) : system(n, true) {}

    void add(int u, int v, Weight bound) { system.addEdge(u, v, bound); }

    Costs solve() const {
        BellmanFord solver;
        Graph g = solver.withSource(system);
        Paths r = solver.run(g, system.order());
        Common().require(!r.negativeCycle, "infeasible constraints");
        r.distance.pop_back();
        return r.distance;
    }
};

struct AllPaths {
    Matrix distance;
    Groups parent;

    List path(int s, int t) const { return Common().restore(parent.at(s), s, t); }

    Matrix initial(const Graph &g) {
        Matrix d(g.order(), Costs(g.order(), INF));
        for (int i = 0; i < g.order(); i++) {
            d[i][i] = 0;
        }
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            d[e.u][e.v] = std::min(d[e.u][e.v], e.w);
            if (!g.directed()) {
                d[e.v][e.u] = std::min(d[e.v][e.u], e.w);
            }
        }
        checkDiagonal(d);
        return d;
    }

    void checkDiagonal(const Matrix &d) {
        for (std::size_t i = 0; i < d.size(); i++) {
            Common().require(d[i][i] >= 0, "negative cycle");
        }
    }

private:
    List buildParents(int s, const Costs &d, const Matrix &w) {
        int n = int(d.size());
        List parent(n, -1), q{s};
        parent[s] = s;
        for (std::size_t i = 0; i < q.size(); i++) {
            int u = q[i];
            for (int v = 0; v < n; v++) {
                if (parent[v] >= 0 || d[v] == INF) {
                    continue;
                }
                if (Common().plusCost(d[u], w[u][v]) == d[v]) {
                    parent[v] = u;
                    q.push_back(v);
                }
            }
        }
        parent[s] = -1;
        return parent;
    }

public:
    void finish(const Matrix &w, Matrix &d) {
        parent.clear();
        for (int s = 0; s < int(d.size()); s++) {
            parent.push_back(buildParents(s, d[s], w));
        }
        distance.swap(d);
    }
};

class MatrixPaths {
    bool square;

public:
    explicit MatrixPaths(bool faster) : square(faster) {}

    Matrix extend(const Matrix &a, const Matrix &b) const {
        int n = int(a.size());
        Common().require(b.size() == a.size(), "dimension mismatch");
        for (int i = 0; i < n; i++) {
            Common().require(a[i].size() == a.size() && b[i].size() == a.size(),
                             "square matrix required");
        }
        Matrix c(n, Costs(n, INF));
        for (int i = 0; i < n; i++) {
            for (int k = 0; k < n; k++) {
                if (a[i][k] == INF) {
                    continue;
                }
                for (int j = 0; j < n; j++) {
                    c[i][j] = std::min(c[i][j], Common().plusCost(a[i][k], b[k][j]));
                }
            }
        }
        return c;
    }

    AllPaths run(const Graph &g) const {
        AllPaths result;
        Matrix w = result.initial(g);
        Matrix d = w;
        long long len = 1;
        while (len < g.order()) {
            if (square) {
                d = extend(d, d);
                len *= 2;
            } else {
                d = extend(d, w);
                len++;
            }
            result.checkDiagonal(d);
        }
        result.finish(w, d);
        return result;
    }
};

class FloydWarshall {
public:
    AllPaths run(const Graph &g) const {
        AllPaths result;
        Matrix w = result.initial(g);
        Matrix d = w;
        int n = g.order();
        for (int k = 0; k < n; k++) {
            for (int i = 0; i < n; i++) {
                if (d[i][k] == INF) {
                    continue;
                }
                for (int j = 0; j < n; j++) {
                    d[i][j] = std::min(d[i][j], Common().plusCost(d[i][k], d[k][j]));
                }
            }
            result.checkDiagonal(d);
        }
        result.finish(w, d);
        return result;
    }

    Groups closure(const Graph &g) {
        int n = g.order();
        Groups a(n, List(n));
        for (int i = 0; i < n; i++) {
            a[i][i] = 1;
        }
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            a[e.u][e.v] = 1;
            if (!g.directed()) {
                a[e.v][e.u] = 1;
            }
        }
        for (int k = 0; k < n; k++) {
            for (int i = 0; i < n; i++) {
                if (!a[i][k]) {
                    continue;
                }
                for (int j = 0; j < n; j++) {
                    a[i][j] |= a[k][j];
                }
            }
        }
        return a;
    }
};

class Johnson {
public:
    AllPaths run(const Graph &g) const {
        int n = g.order();
        BellmanFord solver;
        Graph h0 = solver.withSource(g);
        Paths b = solver.run(h0, n);
        Common().require(!b.negativeCycle, "negative cycle");
        Graph reweighted(n, true);
        for (int u = 0; u < n; u++) {
            for (int id : g.incident(u)) {
                Edge e = g.edge(id);
                int v = e.other(u);
                Weight w = Common().plusCost(e.w, b.distance[u]);
                reweighted.addEdge(u, v, Common().plusCost(w, -b.distance[v]));
            }
        }
        AllPaths result;
        Dijkstra dijkstra;
        for (int i = 0; i < n; i++) {
            Paths r = dijkstra.run(reweighted, i);
            for (int j = 0; j < n; j++) {
                Weight d = Common().plusCost(r.distance[j], -b.distance[i]);
                r.distance[j] = Common().plusCost(d, b.distance[j]);
            }
            result.distance.push_back(r.distance);
            result.parent.push_back(r.parent);
        }
        return result;
    }
};
}
