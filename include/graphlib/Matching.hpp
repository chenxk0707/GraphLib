#pragma once
#include "Traversal.hpp"

namespace graphlib {
struct Matching {
    List mate;

    explicit Matching(int n) : mate(n, -1) {}

    void pair(int u, int v) {
        mate[u] = v;
        mate[v] = u;
    }

    int size() const {
        int cnt = 0;
        for (int v : mate) {
            if (v >= 0) {
                cnt++;
            }
        }
        return cnt / 2;
    }

    bool perfect() const { return 2 * size() == int(mate.size()); }

    List edges(const Graph &g) const {
        List ids;
        for (int u = 0; u < g.order(); u++) {
            if (mate[u] > u) {
                int id = g.firstEdge(u, mate[u]);
                Common().require(id >= 0, "matching edge missing");
                ids.push_back(id);
            }
        }
        return ids;
    }
};

class Hungarian {
    bool dfsAP(const Graph &g, Matching &m, List &seen, int u, int root) const {
        for (int i : g.incident(u)) {
            int v = g.edge(i).other(u);
            if (seen[v] == root) {
                continue;
            }
            seen[v] = root;
            if (m.mate[v] == -1 || dfsAP(g, m, seen, m.mate[v], root)) {
                m.pair(u, v);
                return true;
            }
        }
        return false;
    }

public:
    Matching run(const Graph &g) const { return run(Bipartition(g)); }

    Matching run(const Bipartition &b) const {
        const Graph &g = b.graph;
        b.check();
        Matching m(g.order());
        List seen(g.order(), -1);
        for (int u = 0; u < g.order(); u++) {
            if (!b.side[u]) {
                dfsAP(g, m, seen, u, u);
            }
        }
        return m;
    }
};

class HKPhase {
private:
    int n, inf;
    Groups edge;
    List left, left_match, right_match, dist;

    bool bfs() {
        List q;
        int head = 0;
        for (int u : left) {
            if (left_match[u] == n) {
                dist[u] = 0;
                q.push_back(u);
            } else {
                dist[u] = inf;
            }
        }
        dist[n] = inf;
        while (head < int(q.size())) {
            int u = q[head++];
            if (dist[u] >= dist[n]) {
                continue;
            }
            for (int v : edge[u]) {
                int next = right_match[v];
                if (dist[next] == inf) {
                    dist[next] = dist[u] + 1;
                    if (next != n) {
                        q.push_back(next);
                    }
                }
            }
        }
        return dist[n] != inf;
    }

    bool dfs(int u) {
        if (u == n) {
            return true;
        }
        for (int v : edge[u]) {
            int next = right_match[v];
            if (dist[next] == dist[u] + 1 && dfs(next)) {
                left_match[u] = v;
                right_match[v] = u;
                return true;
            }
        }
        dist[u] = inf;
        return false;
    }

public:
    explicit HKPhase(const Bipartition &b)
        : n(b.graph.order()), inf(n + 1), edge(n), left_match(n, n), right_match(n, n), dist(n + 1) {
        b.check();
        for (int u = 0; u < n; u++) {
            if (b.side[u] == 0) {
                left.push_back(u);
                for (int id : b.graph.incident(u)) {
                    edge[u].push_back(b.graph.edge(id).other(u));
                }
            }
        }
    }

    Matching solve() {
        while (bfs()) {
            for (int u : left) {
                if (left_match[u] == n) {
                    dfs(u);
                }
            }
        }
        Matching answer(n);
        for (int u : left) {
            if (left_match[u] != n) {
                answer.pair(u, left_match[u]);
            }
        }
        return answer;
    }
};

class HopcroftKarp {
public:
    Matching run(const Graph &g) const { return run(Bipartition(g)); }

    Matching run(const Bipartition &b) const {
        HKPhase phase(b);
        return phase.solve();
    }
};

struct BlossomTree {
    List base, prev, outer, flower;
};

class Blossom {
    int commonBase(const BlossomTree &tree, const List &mate, int u, int v) const {
        List path(mate.size());
        while (true) {
            u = tree.base[u];
            path[u] = 1;
            if (mate[u] < 0) {
                break;
            }
            u = tree.prev[mate[u]];
        }
        while (!path[tree.base[v]]) {
            v = tree.prev[mate[tree.base[v]]];
        }
        return tree.base[v];
    }

    void markPath(BlossomTree &tree, const List &mate, int v, int b, int child) const {
        while (tree.base[v] != b) {
            tree.flower[tree.base[v]] = tree.flower[tree.base[mate[v]]] = 1;
            tree.prev[v] = child;
            child = mate[v];
            v = tree.prev[child];
        }
    }

    void augment(const BlossomTree &tree, List &mate, int v) const {
        while (v != -1) {
            int u = tree.prev[v], next = mate[u];
            mate[u] = v;
            mate[v] = u;
            v = next;
        }
    }

    void shrink(BlossomTree &tree, const List &mate, std::queue<int> &q, int u, int v) const {
        int b = commonBase(tree, mate, u, v);
        tree.flower.assign(mate.size(), 0);
        markPath(tree, mate, u, b, v);
        markPath(tree, mate, v, b, u);
        for (int i = 0; i < int(mate.size()); i++) {
            if (!tree.flower[tree.base[i]]) {
                continue;
            }
            tree.base[i] = b;
            if (!tree.outer[i]) {
                q.push(i);
                tree.outer[i] = 1;
            }
        }
    }

    void search(const Graph &g, List &mate, int root) const {
        int n = g.order();
        BlossomTree tree;
        tree.prev.assign(n, -1);
        tree.base = Common().range(n);
        tree.outer.assign(n, 0);
        std::queue<int> q;
        q.push(root);
        tree.outer[root] = 1;
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int id : g.incident(u)) {
                int v = g.edge(id).other(u);
                if (tree.base[v] == tree.base[u] || mate[u] == v) {
                    continue;
                }
                if (v == root || (mate[v] != -1 && tree.prev[mate[v]] != -1)) {
                    shrink(tree, mate, q, u, v);
                    continue;
                }
                if (tree.prev[v] >= 0) {
                    continue;
                }
                tree.prev[v] = u;
                if (mate[v] < 0) {
                    augment(tree, mate, v);
                    return;
                }
                q.push(mate[v]);
                tree.outer[mate[v]] = 1;
            }
        }
    }

public:
    Matching run(const Graph &g) const {
        g.undirected();
        Matching m(g.order());
        for (int i = 0; i < g.order(); i++) {
            if (m.mate[i] < 0) {
                search(g, m.mate, i);
            }
        }
        return m;
    }
};
}
