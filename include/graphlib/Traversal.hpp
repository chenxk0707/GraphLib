#pragma once
#include "Graph.hpp"

namespace graphlib {
struct SearchResult {
    int source;
    List order, parent, depth;

    SearchResult(int n, int s) : source(s), parent(n, -1), depth(n, -1) {}

    List path(int v) const { return Common().restore(parent, source, v); }

    bool discover(int u, int v) {
        if (depth[v] >= 0) {
            return false;
        }
        parent[v] = u;
        depth[v] = depth[u] + 1;
        return true;
    }
};

struct DFSInfo {
    int now;
    List nearedge;
    int next_edge = 0;
    int parent_edge;
    int children_count = 0;

    DFSInfo(const Graph &g, int u, int id = -1) : now(u), nearedge(g.incident(u)), parent_edge(id) {}

    int next() {
        if (next_edge == int(nearedge.size())) {
            return -1;
        }
        return nearedge[next_edge++];
    }
};

class Traversal {
private:
    bool breadth;

    void visit(const Graph &g, int s, SearchResult &r) const {
        std::vector<DFSInfo> stack;
        stack.push_back(DFSInfo(g, s));
        r.order.push_back(s);
        while (!stack.empty()) {
            int now = stack.back().now;
            int id = stack.back().next();
            if (id == -1) {
                stack.pop_back();
                continue;
            }
            int next = g.edge(id).other(now);
            if (r.discover(now, next)) {
                r.order.push_back(next);
                stack.push_back(DFSInfo(g, next));
            }
        }
    }

    void walk(const Graph &g, int s, SearchResult &r) const {
        List q = {s};
        int head = 0;
        while (head < int(q.size())) {
            int u = q[head++];
            r.order.push_back(u);
            for (int id : g.incident(u)) {
                int v = g.edge(id).other(u);
                if (r.discover(u, v)) {
                    q.push_back(v);
                }
            }
        }
    }

    void search(const Graph &g, int s, SearchResult &r) const {
        r.depth[s] = 0;
        if (breadth) {
            walk(g, s, r);
        } else {
            visit(g, s, r);
        }
    }

public:
    explicit Traversal(bool useBFS) : breadth(useBFS) {}

    SearchResult run(const Graph &g, int s) const {
        g.check(s);
        SearchResult result(g.order(), s);
        search(g, s, result);
        return result;
    }

    bool reachable(const Graph &g, int s, int t) const {
        g.check(t);
        return run(g, s).depth[t] >= 0;
    }

    Groups components(const Graph &g) const {
        g.undirected();
        SearchResult result(g.order(), 0);
        Groups groups;
        for (int i = 0; i < g.order(); i++) {
            if (result.depth[i] == -1) {
                result.order.clear();
                search(g, i, result);
                groups.push_back(result.order);
            }
        }
        return groups;
    }

    bool connected(const Graph &g) const {
        g.undirected();
        return g.order() == 0 || int(run(g, 0).order.size()) == g.order();
    }
};

class DFS {
    Traversal search{false};

public:
    SearchResult run(const Graph &g, int s) const { return search.run(g, s); }
    bool reachable(const Graph &g, int s, int t) const { return search.reachable(g, s, t); }
    Groups components(const Graph &g) const { return search.components(g); }
    bool connected(const Graph &g) const { return search.connected(g); }
};

class BFS {
    Traversal search{true};

public:
    SearchResult run(const Graph &g, int s) const { return search.run(g, s); }
    bool reachable(const Graph &g, int s, int t) const { return search.reachable(g, s, t); }
    Groups components(const Graph &g) const { return search.components(g); }
    bool connected(const Graph &g) const { return search.connected(g); }
};

class DFSBpt {
    bool visit(const Graph &g, int u, int c, List &color) {
        color[u] = c;
        for (int id : g.incident(u)) {
            int v = g.edge(id).other(u);
            if (color[v] == c || (color[v] < 0 && !visit(g, v, 1 - c, color))) {
                return false;
            }
        }
        return true;
    }

public:
    List run(const Graph &g) {
        g.undirected();
        List color(g.order(), -1);
        for (int i = 0; i < g.order(); i++) {
            if (color[i] < 0 && !visit(g, i, 0, color)) {
                return {};
            }
        }
        return color;
    }
};

class Bipartition {
    bool bfs(const Graph &g, int s, List &color) {
        List q = {s};
        int head = 0;
        color[s] = 0;
        while (head < int(q.size())) {
            int u = q[head++];
            for (int id : g.incident(u)) {
                int v = g.edge(id).other(u);
                if (color[u] == color[v]) {
                    return false;
                }
                if (color[v] < 0) {
                    color[v] = 1 - color[u];
                    q.push_back(v);
                }
            }
        }
        return true;
    }

public:
    const Graph &graph;
    const List side;

    explicit Bipartition(const Graph &g, bool breadth = false) : graph(g), side(run(g, breadth)) {}

    bool valid() const { return int(side.size()) == graph.order(); }

    void check() const {
        Common().require(valid(), "bipartite graph required");
    }

private:
    List run(const Graph &g, bool breadth) {
        if (!breadth) {
            DFSBpt dfs;
            return dfs.run(g);
        }
        g.undirected();
        List color(g.order(), -1);
        for (int s = 0; s < g.order(); s++) {
            if (color[s] < 0 && !bfs(g, s, color)) {
                return {};
            }
        }
        return color;
    }
};

struct Blocks {
    List cuts, bridges, discovery, low;
    Groups edges, vertices;

    Graph blockCutTree() const {
        int count = int(edges.size());
        Graph tree(count + int(cuts.size()));
        List node(low.size(), -1);
        for (int u : cuts) {
            node[u] = count++;
        }
        for (int i = 0; i < int(vertices.size()); i++) {
            for (int v : vertices[i]) {
                if (node[v] != -1) {
                    tree.addEdge(i, node[v]);
                }
            }
        }
        return tree;
    }
};

class DFSBlk {
private:
    Blocks result;
    int time = 0;
    List output, edgeStack;
    std::vector<bool> cut;

    void emit(int r, int father, int id) {
        List component;
        while (output.back() != r) {
            component.push_back(output.back());
            output.pop_back();
        }
        component.push_back(r);
        output.pop_back();
        component.push_back(father);
        result.vertices.push_back(component);

        result.edges.push_back({});
        while (edgeStack.back() != id) {
            result.edges.back().push_back(edgeStack.back());
            edgeStack.pop_back();
        }
        result.edges.back().push_back(id);
        edgeStack.pop_back();
    }

    void discover(int u) {
        result.discovery[u] = result.low[u] = ++time;
        output.push_back(u);
    }

    void finish(const DFSInfo &parent, int r, int id) {
        int father = parent.now;
        result.low[father] = std::min(result.low[father], result.low[r]);
        if (result.low[r] > result.discovery[father]) {
            result.bridges.push_back(id);
        }
        if (result.low[r] >= result.discovery[father]) {
            if (parent.parent_edge != -1 || parent.children_count > 1) {
                cut[father] = true;
            }
            emit(r, father, id);
        }
    }

    void dfs(const Graph &g, int start) {
        std::vector<DFSInfo> stack;
        discover(start);
        stack.push_back(DFSInfo(g, start));
        while (!stack.empty()) {
            int r = stack.back().now;
            int id = stack.back().next();
            if (id == -1) {
                int parent_edge = stack.back().parent_edge;
                stack.pop_back();
                if (!stack.empty()) {
                    finish(stack.back(), r, parent_edge);
                } else {
                    output.pop_back();
                }
                continue;
            }
            if (id == stack.back().parent_edge) {
                continue;
            }
            int v = g.edge(id).other(r);
            if (v == r) {
                result.edges.push_back({id});
                result.vertices.push_back({r});
            } else if (!result.discovery[v]) {
                stack.back().children_count++;
                edgeStack.push_back(id);
                discover(v);
                stack.push_back(DFSInfo(g, v, id));
            } else if (result.discovery[v] < result.discovery[r]) {
                result.low[r] = std::min(result.low[r], result.discovery[v]);
                edgeStack.push_back(id);
            }
        }
    }

public:
    Blocks run(const Graph &g) {
        g.undirected();
        int n = g.order();
        time = 0;
        output.clear();
        edgeStack.clear();
        cut.assign(n, false);
        result = Blocks();
        result.discovery.resize(n);
        result.low.resize(n);
        for (int u = 0; u < n; ++u) {
            if (!result.discovery[u]) {
                dfs(g, u);
                if (!g.degree(u)) {
                    result.edges.push_back({});
                    result.vertices.push_back({u});
                }
            }
        }
        for (int i = 0; i < n; i++) {
            if (cut[i]) {
                result.cuts.push_back(i);
            }
        }
        return result;
    }
};

class Trees {
public:
    bool forest(const Graph &g) {
        DFS dfs;
        return g.size() + int(dfs.components(g).size()) == g.order();
    }

    bool tree(const Graph &g) {
        g.undirected();
        DFS dfs;
        return g.order() > 0 && g.size() == g.order() - 1 && dfs.connected(g);
    }
};

class Hamilton {
public:
    bool dirac(const Graph &g) {
        g.simple();
        if (g.order() < 3) {
            return false;
        }
        for (int i = 0; i < g.order(); ++i) {
            if (2 * g.degree(i) < g.order()) {
                return false;
            }
        }
        return true;
    }

    bool ore(const Graph &g) {
        g.simple();
        if (g.order() < 3) {
            return false;
        }
        for (int i = 0; i < g.order(); ++i) {
            for (int j = 0; j < i; ++j) {
                if (!g.adjacent(i, j) && g.degree(i) + g.degree(j) < g.order()) {
                    return false;
                }
            }
        }
        return true;
    }

    Graph pathToCycle(const Graph &g) {
        g.simple();
        Common().require(g.order() >= 2, "need two vertices");
        return g.join(Graph(1));
    }

    Graph cycleToPath(const Graph &g, int v = 0) {
        g.simple();
        g.check(v);
        Common().require(g.order() >= 3, "need three vertices");
        Graph h = g;
        int copy = h.addVertex();
        for (int id : g.incident(v)) {
            h.addEdge(copy, g.edge(id).other(v));
        }
        h.addEdge(v, h.addVertex());
        h.addEdge(copy, h.addVertex());
        return h;
    }
};

struct StrongResult {
    Groups components;
    List group;
    Graph condensed;

    bool strong() const { return components.size() <= 1; }
};

struct SCCNode {
    List neighbor;
    int d = 0, low = 0, next = 0;
    bool instack = false;
};

class Tarjan {
private:
    StrongResult result;
    std::vector<SCCNode> p;
    List stack, component;
    int time = 0;

    void discover(int i) {
        p[i].d = p[i].low = ++time;
        stack.push_back(i);
        component.push_back(i);
        p[i].instack = true;
    }

    void collect(int r) {
        int id = result.condensed.addVertex();
        result.components.push_back({});
        int v;
        do {
            v = component.back();
            component.pop_back();
            p[v].instack = false;
            result.group[v] = id;
            result.components.back().push_back(v);
        } while (v != r);
    }

    void dfsSCC(int start) {
        discover(start);
        while (!stack.empty()) {
            int r = stack.back();
            if (p[r].next < int(p[r].neighbor.size())) {
                int i = p[r].neighbor[p[r].next++];
                if (!p[i].d) {
                    discover(i);
                } else if (p[i].instack) {
                    p[r].low = std::min(p[r].low, p[i].d);
                }
                continue;
            }
            if (p[r].low == p[r].d) {
                collect(r);
            }
            stack.pop_back();
            if (!stack.empty()) {
                int f = stack.back();
                p[f].low = std::min(p[f].low, p[r].low);
            }
        }
    }

    void addArcs(int i, List &seen) {
        for (int u : result.components[i]) {
            for (int v : p[u].neighbor) {
                int j = result.group[v];
                if (j != i && seen[j] != i) {
                    seen[j] = i;
                    result.condensed.addEdge(i, j);
                }
            }
        }
    }

public:
    StrongResult run(const Graph &g) {
        Common().require(g.directed(), "directed graph required");
        int n = g.order();
        time = 0;
        stack.clear();
        component.clear();
        p.assign(n, SCCNode());
        result.components.clear();
        result.group.assign(g.order(), -1);
        result.condensed = Graph(0, true);
        for (int i = 0; i < g.order(); i++) {
            for (int id : g.incident(i)) {
                p[i].neighbor.push_back(g.edge(id).v);
            }
        }
        for (int i = 0; i < n; i++) {
            if (!p[i].d) {
                dfsSCC(i);
            }
        }
        List seen(result.components.size(), -1);
        for (int i = 0; i < int(result.components.size()); i++) {
            addArcs(i, seen);
        }
        return result;
    }

    bool strong(const Graph &g) { return run(g).strong(); }

    bool weak(const Graph &g) {
        DFS dfs;
        return dfs.connected(g.underlying());
    }
};

class StrongOrientation {
    void orient(const Graph &g, int u, List &visited, List &used, Graph &result) {
        visited[u] = 1;
        for (int i : g.incident(u)) {
            if (!used[i]) {
                used[i] = 1;
                Edge e = g.edge(i);
                int v = e.other(u);
                result.addEdge(u, v, e.w);
                if (!visited[v]) {
                    orient(g, v, visited, used, result);
                }
            }
        }
    }

public:
    bool possible(const Graph &g) {
        DFS dfs;
        DFSBlk blocks;
        return g.order() > 0 && dfs.connected(g) && blocks.run(g).bridges.empty();
    }

    Graph run(const Graph &g) {
        Common().require(possible(g), "no strong orientation");
        Graph result(g.order(), true);
        List visited(g.order()), used(g.size());
        orient(g, 0, visited, used, result);
        return result;
    }
};
}
