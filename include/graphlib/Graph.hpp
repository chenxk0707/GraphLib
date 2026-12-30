#pragma once
#include "Common.hpp"
#include <iostream>
#include <set>
#include <unordered_set>

namespace graphlib {
struct Edge {
    int u, v;
    Weight w = 1;

    int other(int x) const {
        Common().require(x == u || x == v, "vertex not incident");
        return x == u ? v : u;
    }
};

class Graph {
private:
    bool oriented;
    bool matrix;
    std::vector<Edge> edge_list;
    Groups nearedge;
    Groups cells, parallel;
    List incoming;

    List remaining(int n, const List &ids) const {
        std::vector<bool> drop(n);
        List keep;
        for (int i : ids) {
            drop.at(i) = true;
        }
        for (int i = 0; i < n; i++) {
            if (!drop[i]) {
                keep.push_back(i);
            }
        }
        return keep;
    }

    void replace(Graph &g) {
        oriented = g.oriented;
        matrix = g.matrix;
        edge_list.swap(g.edge_list);
        nearedge.swap(g.nearedge);
        cells.swap(g.cells);
        parallel.swap(g.parallel);
        incoming.swap(g.incoming);
    }

    Graph copyEdges(int n, bool directed) const {
        Graph g(n, directed, matrix);
        for (Edge e : edge_list) {
            g.addEdge(e.u, e.v, e.w);
        }
        return g;
    }

    void link(int a, int b, int id) {
        incoming[b]++;
        if (!matrix) {
            nearedge[a].push_back(id);
            return;
        }
        if (cells[a][b] == -1) {
            cells[a][b] = int(parallel.size());
            parallel.push_back({});
        }
        int k = cells[a][b];
        parallel[k].push_back(id);
    }

public:
    explicit Graph(int n = 0, bool directed = false, bool useMatrix = false)
        : oriented(directed), matrix(useMatrix) {
        Common().require(n >= 0, "negative order");
        incoming.resize(n);
        if (!matrix) {
            nearedge.resize(n);
        } else {
            cells.assign(n, List(n, -1));
        }
    }

    int order() const { return int(incoming.size()); }

    int size() const { return int(edge_list.size()); }

    bool directed() const { return oriented; }

    bool storage() const { return matrix; }

    void check(int v) const { Common().require(v >= 0 && v < order(), "vertex out of range"); }

    Edge edge(int id) const { return edge_list.at(id); }

    std::vector<Edge> edges() const { return edge_list; }

    int addVertex() {
        incoming.push_back(0);
        if (!matrix) {
            nearedge.push_back({});
        } else {
            for (int i = 0; i < order() - 1; i++) {
                cells[i].push_back(-1);
            }
            cells.push_back(List(order(), -1));
        }
        return order() - 1;
    }

    int addEdge(int u, int v, Weight w = 1) {
        check(u);
        check(v);
        Common().require(-INF < w && w < INF, "invalid weight");
        int id = size();
        edge_list.push_back({u, v, w});
        link(u, v, id);
        if (!oriented && u != v) {
            link(v, u, id);
        }
        if (!oriented && u == v) {
            incoming[u]++;
        }
        return id;
    }

    void setWeight(int id, Weight w) {
        Common().require(-INF < w && w < INF, "invalid weight");
        edge_list.at(id).w = w;
    }

    Groups adjacency() const {
        if (!matrix) {
            return nearedge;
        }
        Groups a(order());
        for (int i = 0; i < order(); i++) {
            a[i] = incident(i);
        }
        return a;
    }

    List incident(int v) const {
        check(v);
        if (!matrix) {
            return nearedge[v];
        }
        List result;
        for (int k : cells[v]) {
            if (k < 0) {
                continue;
            }
            for (int id : parallel[k]) {
                result.push_back(id);
            }
        }
        return result;
    }

    List between(int u, int v) const {
        check(u);
        check(v);
        if (matrix) {
            int k = cells[u][v];
            return k < 0 ? List{} : parallel[k];
        }
        List result;
        for (int id : nearedge[u]) {
            if (edge(id).other(u) == v) {
                result.push_back(id);
            }
        }
        return result;
    }

    int edge_multiplicity(int u, int v) const {
        check(u);
        check(v);
        if (matrix) {
            int k = cells[u][v];
            return k < 0 ? 0 : int(parallel[k].size());
        }
        int count = 0;
        for (int id : nearedge[u]) {
            if (edge(id).other(u) == v) {
                count++;
            }
        }
        return count;
    }

    int firstEdge(int u, int v) const {
        check(u);
        check(v);
        if (matrix) {
            int k = cells[u][v];
            return k < 0 ? -1 : parallel[k].front();
        }
        for (int id : nearedge[u]) {
            if (edge(id).other(u) == v) {
                return id;
            }
        }
        return -1;
    }

    bool adjacent(int u, int v) const { return firstEdge(u, v) != -1; }

    int inDegree(int v) const {
        check(v);
        return incoming[v];
    }

    int outDegree(int v) const {
        check(v);
        if (!oriented) {
            return incoming[v];
        }
        if (!matrix) {
            return int(nearedge[v].size());
        }
        int d = 0;
        for (int k : cells[v]) {
            if (k != -1) {
                d += int(parallel[k].size());
            }
        }
        return d;
    }

    int degree(int v) const { return oriented ? inDegree(v) + outDegree(v) : inDegree(v); }

    List degrees() const {
        List d(order());
        for (int i = 0; i < order(); i++) {
            d[i] = degree(i);
        }
        return d;
    }

    int delta() const {
        int d = 0;
        for (int u = 0; u < order(); ++u) {
            d = std::max(d, degree(u));
        }
        return d;
    }

    void undirected() const { Common().require(!oriented, "undirected graph required"); }

    void loopless() const {
        for (Edge e : edge_list) {
            Common().require(e.u != e.v, "loops not allowed");
        }
    }

    void simple() const {
        undirected();
        loopless();
        std::set<Pair> seen;
        for (Edge e : edge_list) {
            int x = std::min(e.u, e.v);
            int y = std::max(e.u, e.v);
            Common().require(!seen.count({x, y}), "parallel edges not allowed");
            seen.insert({x, y});
        }
    }

    Graph project(const List &vertices, const List &ids) const {
        List remap(order(), -1);
        Graph newGraph(0, oriented, matrix);
        for (int u : vertices) {
            check(u);
            Common().require(remap[u] < 0, "duplicate vertex");
            remap[u] = newGraph.addVertex();
        }
        std::vector<bool> used(size());
        for (int id : ids) {
            Edge e = edge(id);
            if (!used[id] && remap[e.u] >= 0 && remap[e.v] >= 0) {
                newGraph.addEdge(remap[e.u], remap[e.v], e.w);
            }
            used[id] = true;
        }
        return newGraph;
    }

    Graph induced(const List &vertices) const { return project(vertices, Common().range(size())); }

    Graph edgeInduced(const List &edge_ids) const {
        std::set<int> vertex_ids;
        for (int id : edge_ids) {
            Edge e = edge(id);
            vertex_ids.insert(e.u);
            vertex_ids.insert(e.v);
        }
        return project(List(vertex_ids.begin(), vertex_ids.end()), edge_ids);
    }

    void removeVertices(const List &vertices) {
        for (int u : vertices) {
            check(u);
        }
        Graph g = induced(remaining(order(), vertices));
        replace(g);
    }

    void removeEdges(const List &ids) {
        Graph g = project(Common().range(order()), remaining(size(), ids));
        replace(g);
    }

    Graph underlying() const { return copyEdges(order(), false); }

    Graph complement() const {
        simple();
        int n = order();
        Graph newGraph(n, false, matrix);
        List neighbor(n, -1);
        for (int i = 0; i < n; i++) {
            for (int id : incident(i)) {
                int j = edge(id).other(i);
                neighbor[j] = i;
            }
            for (int j = i + 1; j < n; j++) {
                if (neighbor[j] != i) {
                    newGraph.addEdge(i, j);
                }
            }
        }
        return newGraph;
    }

    Graph intersection(const Graph &b) const {
        simple();
        b.simple();
        Graph g(std::min(order(), b.order()), false, matrix);
        for (Edge e : edge_list) {
            if (e.u < g.order() && e.v < g.order() && b.adjacent(e.u, e.v)) {
                g.addEdge(e.u, e.v, e.w);
            }
        }
        return g;
    }

    Graph unite(const Graph &b) const {
        simple();
        b.simple();
        Graph g = copyEdges(std::max(order(), b.order()), false);
        for (Edge e : b.edge_list) {
            if (!g.adjacent(e.u, e.v)) {
                g.addEdge(e.u, e.v, e.w);
            }
        }
        return g;
    }

    Graph disjointUnion(const Graph &b) const {
        Common().require(oriented == b.directed(), "direction mismatch");
        Graph g = copyEdges(order() + b.order(), oriented);
        for (Edge e : b.edge_list) {
            g.addEdge(order() + e.u, order() + e.v, e.w);
        }
        return g;
    }

    Graph join(const Graph &b) const {
        undirected();
        b.undirected();
        Graph g = disjointUnion(b);
        for (int i = 0; i < order(); ++i) {
            for (int j = order(); j < g.order(); ++j) {
                g.addEdge(i, j);
            }
        }
        return g;
    }

    void read(std::istream &input, bool useMatrix = false) {
        int n, m, d;
        Common().require(bool(input >> n >> m >> d) && m >= 0 && (d == 0 || d == 1),
                         "bad graph header");
        Graph g(n, d == 1, useMatrix);
        while (m--) {
            Edge e;
            Common().require(bool(input >> e.u >> e.v >> e.w), "bad edge");
            g.addEdge(e.u, e.v, e.w);
        }
        replace(g);
    }

    void write(std::ostream &output) const {
        output << order() << " " << size() << " " << int(oriented) << "\n";
        for (Edge e : edge_list) {
            output << e.u << " " << e.v << " " << e.w << "\n";
        }
    }
};

class GraphPair {
private:
    long long n, total;
    std::unordered_set<long long> S1, S2;
    bool inv1 = false, inv2 = false;
    long long inter = 0;

    long long key(int u, int v) const {
        Common().require(u >= 0 && u < n && v >= 0 && v < n && u != v, "invalid simple edge");
        if (u > v) {
            std::swap(u, v);
        }
        return u * n + v;
    }

    void toggle(std::unordered_set<long long> &edges, const std::unordered_set<long long> &other,
                long long k) {
        if (edges.count(k)) {
            edges.erase(k);
            if (other.count(k)) {
                inter--;
            }
        } else {
            edges.insert(k);
            if (other.count(k)) {
                inter++;
            }
        }
    }

public:
    explicit GraphPair(int n_) : n(n_), total(n * (n - 1) / 2) {
        Common().require(n >= 0, "negative order");
    }

    void toggle_edges(int graph_id, const std::vector<Pair> &edges) {
        Common().require(graph_id == 1 || graph_id == 2, "invalid graph id");
        for (Pair e : edges) {
            long long k = key(e.first, e.second);
            if (graph_id == 1) {
                toggle(S1, S2, k);
            } else {
                toggle(S2, S1, k);
            }
        }
    }

    void complement(int graph_id) {
        Common().require(graph_id == 1 || graph_id == 2, "invalid graph id");
        if (graph_id == 1) {
            inv1 = !inv1;
        } else {
            inv2 = !inv2;
        }
    }

    std::pair<long long, long long> edge_counts() const {
        long long x = S1.size(), y = S2.size();
        return {inv1 ? total - x : x, inv2 ? total - y : y};
    }

    std::pair<long long, long long> intersection_union_edge_counts() const {
        long long x = S1.size(), y = S2.size();
        long long both = inter;
        if (inv1 && inv2) {
            both = total - (x + y - inter);
        } else if (inv1) {
            both = y - inter;
        } else if (inv2) {
            both = x - inter;
        }
        std::pair<long long, long long> counts = edge_counts();
        return {both, counts.first + counts.second - both};
    }
};

class DisjointSet {
    List parent, rank;

public:
    explicit DisjointSet(int n) : parent(Common().range(n)), rank(n) {}

    int find(int x) {
        if (parent[x] != x) {
            parent[x] = find(parent[x]);
        }
        return parent[x];
    }

    bool merge(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) {
            return false;
        }
        if (rank[a] < rank[b]) {
            std::swap(a, b);
        }
        parent[b] = a;
        if (rank[a] == rank[b]) {
            rank[a]++;
        }
        return true;
    }
};
}
