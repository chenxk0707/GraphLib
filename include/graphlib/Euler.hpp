#pragma once
#include "Traversal.hpp"

namespace graphlib {
struct Trail {
    List vertices, edges;

    bool closed() const { return vertices.empty() || vertices.front() == vertices.back(); }
};

class Euler {
public:
    int start(const Graph &g) {
        g.undirected();
        int first = -1, odd = 0;
        for (int i = 0; i < g.order(); ++i) {
            if (g.degree(i)) {
                if (first < 0) {
                    first = i;
                }
                if (g.degree(i) % 2) {
                    first = i;
                    odd++;
                }
            }
        }
        if (!g.size()) {
            return g.order() ? 0 : -1;
        }
        if (odd != 0 && odd != 2) {
            return -2;
        }
        DFS dfs;
        SearchResult r = dfs.run(g, first);
        for (int i = 0; i < g.order(); ++i) {
            if (g.degree(i) && r.depth[i] < 0) {
                return -2;
            }
        }
        return first;
    }

    const Graph &graph;
    const int first;

    explicit Euler(const Graph &g) : graph(g), first(start(g)) {}

    bool exists() const { return first != -2; }

    int startVertex() const {
        Common().require(exists(), "no Euler trail");
        return first;
    }

    bool circuit() const {
        return first == -1 || (first >= 0 && graph.degree(first) % 2 == 0);
    }
};

class UnusedEdges {
private:
    Groups a;
    List used;

public:
    explicit UnusedEdges(const Graph &g) : a(g.adjacency()), used(g.size()) {}

    int take(int u) {
        while (!a[u].empty()) {
            int id = a[u].back();
            a[u].pop_back();
            if (!used[id]) {
                used[id] = 1;
                return id;
            }
        }
        return -1;
    }
};

class Hierholzer {
public:
    Trail run(const Graph &g) { return run(Euler(g)); }

    Trail run(const Euler &info) {
        const Graph &g = info.graph;
        int s = info.startVertex();
        if (s == -1) {
            return {};
        }
        UnusedEdges edges(g);
        Trail r;
        std::vector<Pair> stack{{s, -1}};
        while (!stack.empty()) {
            int u = stack.back().first;
            int id = edges.take(u);
            if (id == -1) {
                int x = stack.back().second;
                stack.pop_back();
                r.vertices.push_back(u);
                if (x != -1) {
                    r.edges.push_back(x);
                }
            } else {
                int v = g.edge(id).other(u);
                stack.push_back({v, id});
            }
        }
        std::reverse(r.vertices.begin(), r.vertices.end());
        std::reverse(r.edges.begin(), r.edges.end());
        return r;
    }
};

class Fleury {
public:
    Trail run(const Graph &g) { return run(Euler(g)); }

    Trail run(const Euler &info) {
        const Graph &g = info.graph;
        int u = info.startVertex();
        if (u == -1) {
            return {};
        }
        Graph rest = g;
        List ids = Common().range(g.size());
        Trail r{{u}, {}};
        DFSBlk search;
        while (rest.size()) {
            List options = rest.incident(u), bridge(rest.size());
            Blocks blocks = search.run(rest);
            for (int i : blocks.bridges) {
                bridge[i] = 1;
            }
            int e = options.front();
            for (int i : options) {
                if (!bridge[i]) {
                    e = i;
                    break;
                }
            }
            u = rest.edge(e).other(u);
            r.vertices.push_back(u);
            r.edges.push_back(ids[e]);
            rest.removeEdges({e});
            ids.erase(ids.begin() + e);
        }
        return r;
    }
};
}
