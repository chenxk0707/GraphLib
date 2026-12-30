#pragma once
#include "Euler.hpp"
#include "Matching.hpp"

namespace graphlib {
struct Coloring {
    List color;

    int count() const {
        int ans = 0;
        for (int x : color) {
            ans = std::max(ans, x);
        }
        return ans;
    }
};

class GreedyColoring {
public:
    Coloring run(const Graph &g) {
        g.undirected();
        g.loopless();
        int delta = g.delta();
        Groups byDegree(delta + 1);
        for (int v = 0; v < g.order(); v++) {
            byDegree[g.degree(v)].push_back(v);
        }
        List order;
        for (int i = delta; i >= 0; i--) {
            for (int v : byDegree[i]) {
                order.push_back(v);
            }
        }
        List colors(g.order()), seen(delta + 2, -1);
        for (int u : order) {
            for (int i : g.incident(u)) {
                seen[colors[g.edge(i).other(u)]] = u;
            }
            int c = 1;
            while (seen[c] == u) {
                ++c;
            }
            colors[u] = c;
        }
        return {colors};
    }
};

class MDMatching {
    List coverSide(const Graph &g, const List &side, int s, int delta) {
        Graph h(g.order());
        List original;
        for (int i = 0; i < g.size(); ++i) {
            Edge e = g.edge(i);
            int v = side[e.u] == s ? e.u : e.v;
            if (g.degree(v) == delta) {
                h.addEdge(e.u, e.v);
                original.push_back(i);
            }
        }
        HopcroftKarp hk;
        Matching m = hk.run(h);
        List ids = m.edges(h);
        for (int i = 0; i < int(ids.size()); i++) {
            ids[i] = original[ids[i]];
        }
        return ids;
    }

    void pick(const Graph &g, const Groups &diff, int u, List &used, List &ans) {
        bool take = true;
        while (true) {
            int id = -1;
            for (int i : diff[u]) {
                if (!used[i]) {
                    id = i;
                    break;
                }
            }
            if (id < 0) {
                break;
            }
            used[id] = 1;
            if (take) {
                ans.push_back(id);
            }
            take = !take;
            u = g.edge(id).other(u);
        }
    }

public:
    List run(const Graph &g) {
        int n = g.order(), delta = g.delta();
        Bipartition b(g);
        b.check();
        if (!delta) {
            return {};
        }
        List times(g.size()), ans;
        for (int s : {0, 1}) {
            for (int i : coverSide(g, b.side, s, delta)) {
                times[i]++;
            }
        }
        Groups diff(n);
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            if (times[i] == 2) {
                ans.push_back(i);
            }
            if (times[i] == 1) {
                diff[e.u].push_back(i);
                diff[e.v].push_back(i);
            }
        }
        List used(g.size());
        for (int u = 0; u < n; u++) {
            if (diff[u].size() == 1 && g.degree(u) == delta) {
                pick(g, diff, u, used, ans);
            }
        }
        for (int u = 0; u < n; u++) {
            if (diff[u].size() == 1) {
                pick(g, diff, u, used, ans);
            }
        }
        for (int u = 0; u < n; u++) {
            pick(g, diff, u, used, ans);
        }
        return ans;
    }
};

class EulerPartition {
    List extract(const Graph &g, UnusedEdges &edges, int u, List &degree) {
        List trail;
        int id = edges.take(u);
        while (id != -1) {
            trail.push_back(id);
            degree[u]--;
            u = g.edge(id).other(u);
            degree[u]--;
            id = edges.take(u);
        }
        return trail;
    }

public:
    Groups run(const Graph &g) {
        g.undirected();
        g.loopless();
        UnusedEdges edges(g);
        List degree = g.degrees();
        Groups trails;
        for (int i = 0; i < g.order(); i++) {
            if (degree[i] % 2) {
                trails.push_back(extract(g, edges, i, degree));
            }
        }
        for (int i = 0; i < g.order(); i++) {
            if (degree[i]) {
                trails.push_back(extract(g, edges, i, degree));
            }
        }
        return trails;
    }
};

class DCEC {
    Graph subgraph(const Graph &g, const List &ids) {
        Graph h(g.order());
        for (int i : ids) {
            Edge e = g.edge(i);
            h.addEdge(e.u, e.v);
        }
        return h;
    }

    void paint(const Graph &g, List ids, List &colors, int &nextColor) {
        if (ids.empty()) {
            return;
        }
        Graph h = subgraph(g, ids);
        int delta = h.delta();
        if (delta == 1) {
            ++nextColor;
            for (int id : ids) {
                colors[id] = nextColor;
            }
            return;
        }
        if (delta % 2) {
            ++nextColor;
            MDMatching matching;
            for (int i : matching.run(h)) {
                colors[ids[i]] = nextColor;
            }
            List remaining;
            for (int id : ids) {
                if (colors[id] == 0) {
                    remaining.push_back(id);
                }
            }
            ids.swap(remaining);
            h = subgraph(g, ids);
        }
        List left, right;
        EulerPartition partition;
        for (const List &trail : partition.run(h)) {
            for (std::size_t j = 0; j < trail.size(); ++j) {
                if (j % 2 == 0) {
                    left.push_back(ids[trail[j]]);
                } else {
                    right.push_back(ids[trail[j]]);
                }
            }
        }
        paint(g, left, colors, nextColor);
        paint(g, right, colors, nextColor);
    }

public:
    Coloring run(const Graph &g) {
        Bipartition b(g);
        b.check();
        List colors(g.size());
        int nextColor = 0;
        paint(g, Common().range(g.size()), colors, nextColor);
        return {colors};
    }
};

class MisraGries {
    int limit;
    Groups at;
    List color;

    int freeColor(int v) const {
        for (int c = 1; c <= limit; c++) {
            if (at[v][c] < 0) {
                return c;
            }
        }
        Common().require(false, "palette exhausted");
        return 0;
    }

    void setColor(const Graph &g, int id, int c) {
        Edge e = g.edge(id);
        int old = color[id];
        if (old) {
            at[e.u][old] = at[e.v][old] = -1;
        }
        if (c) {
            at[e.u][c] = at[e.v][c] = id;
        }
        color[id] = c;
    }

    void invert(const Graph &g, int x, int c, int d) {
        if (c == d) {
            return;
        }
        List chain;
        int u = x, wanted = d;
        while (at[u][wanted] >= 0) {
            int id = at[u][wanted];
            chain.push_back(id);
            u = g.edge(id).other(u);
            wanted = c + d - wanted;
        }
        for (int i : chain) {
            setColor(g, i, 0);
        }
        for (std::size_t i = 0; i < chain.size(); i++) {
            setColor(g, chain[i], i % 2 ? d : c);
        }
    }

    void insert(const Graph &g, int id) {
        int x = g.edge(id).u, last = g.edge(id).v;
        List fan{id}, inFan(g.order());
        inFan[last] = 1;
        List edges = g.incident(x);
        while (true) {
            int add = -1;
            for (int i : edges) {
                if (color[i] && !inFan[g.edge(i).other(x)] && at[last][color[i]] < 0) {
                    add = i;
                    break;
                }
            }
            if (add < 0) {
                break;
            }
            fan.push_back(add);
            last = g.edge(add).other(x);
            inFan[last] = 1;
        }
        int c = freeColor(x), d = freeColor(last);
        invert(g, x, c, d);
        std::size_t stop = 0;
        while (stop < fan.size() && at[g.edge(fan[stop]).other(x)][d] >= 0) {
            ++stop;
        }
        Common().require(stop < fan.size(), "invalid fan");
        for (std::size_t j = 0; j < stop; j++) {
            int c2 = color[fan[j + 1]];
            setColor(g, fan[j + 1], 0);
            setColor(g, fan[j], c2);
        }
        setColor(g, fan[stop], d);
    }

public:
    Coloring run(const Graph &g) {
        g.simple();
        limit = g.delta() + 1;
        at.assign(g.order(), List(limit + 1, -1));
        color.assign(g.size(), 0);
        for (int i = 0; i < g.size(); i++) {
            insert(g, i);
        }
        return {color};
    }
};
}
