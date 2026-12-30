#pragma once
#include "Coloring.hpp"

namespace graphlib {
struct Embedding {
    bool planar = false;
    Groups faces;
    List faceOf;

    Graph dual() const {
        Common().require(planar, "nonplanar graph");
        Graph result(int(faces.size()));
        for (std::size_t i = 0; i < faceOf.size(); i += 2) {
            result.addEdge(faceOf[i], faceOf[i + 1]);
        }
        return result;
    }

    Coloring faceColoring() const { return faceColoring(dual()); }

    Coloring faceColoring(const Graph &d) const {
        Graph simple(d.order());
        for (int i = 0; i < d.size(); i++) {
            Edge e = d.edge(i);
            if (e.u != e.v && !simple.adjacent(e.u, e.v)) {
                simple.addEdge(e.u, e.v);
            }
        }
        GreedyColoring greedy;
        return greedy.run(simple);
    }
};

struct PlanarSegment {
    List edges, contacts, allowed;
};

class DMP {
    int origin(const Graph &g, int d) const {
        Edge e = g.edge(d / 2);
        return d % 2 ? e.v : e.u;
    }

    int globalDart(const List &ids, int d) { return 2 * ids[d / 2] + d % 2; }

    Graph block;
    Groups a, faces;
    List placed, in;
    int left;

    List route(const List &edges, int s, int t) const {
        Groups sub(block.order());
        for (int i : edges) {
            Edge e = block.edge(i);
            sub[e.u].push_back(2 * i);
            sub[e.v].push_back(2 * i + 1);
        }
        List from(block.order(), -1), q{s};
        from[s] = -2;
        for (std::size_t j = 0; j < q.size() && from[t] == -1; j++) {
            for (int d : sub[q[j]]) {
                int v = origin(block, d ^ 1);
                if (from[v] != -1 || (in[v] && v != t)) {
                    continue;
                }
                from[v] = d;
                q.push_back(v);
            }
        }
        Common().require(from[t] >= 0, "missing segment path");
        List path;
        while (t != s) {
            int d = from[t];
            path.push_back(d);
            t = origin(block, d);
        }
        std::reverse(path.begin(), path.end());
        return path;
    }

    List reversePath(const List &path) {
        List r;
        for (int i = int(path.size()) - 1; i >= 0; i--) {
            r.push_back(path[i] ^ 1);
        }
        return r;
    }

    void place(const List &path) {
        for (int d : path) {
            placed[d / 2] = 1;
            in[origin(block, d)] = in[origin(block, d ^ 1)] = 1;
            --left;
        }
    }

    bool fits(const PlanarSegment &piece, const List &stamp, int f) const {
        for (int v : piece.contacts) {
            if (stamp[v] != f) {
                return false;
            }
        }
        return true;
    }

    void extend(PlanarSegment &p, int u, int k, List &seen, List &mark) const {
        if (mark[u] == k) {
            return;
        }
        mark[u] = k;
        if (in[u]) {
            p.contacts.push_back(u);
            return;
        }
        for (int id : a[u]) {
            if (!seen[id]) {
                seen[id] = 1;
                p.edges.push_back(id);
            }
        }
    }

    std::vector<PlanarSegment> segments() const {
        std::vector<PlanarSegment> pieces;
        List seen = placed;
        List mark(block.order(), -1);
        for (int i = 0; i < block.size(); i++) {
            if (seen[i]) {
                continue;
            }
            int k = int(pieces.size());
            PlanarSegment p;
            p.edges.push_back(i);
            seen[i] = 1;
            for (std::size_t j = 0; j < p.edges.size(); j++) {
                Edge e = block.edge(p.edges[j]);
                extend(p, e.u, k, seen, mark);
                extend(p, e.v, k, seen, mark);
            }
            pieces.push_back(p);
        }
        List stamp(block.order(), -1);
        for (int f = 0; f < int(faces.size()); f++) {
            for (int d : faces[f]) {
                stamp[origin(block, d)] = f;
            }
            for (PlanarSegment &piece : pieces) {
                if (fits(piece, stamp, f)) {
                    piece.allowed.push_back(f);
                }
            }
        }
        return pieces;
    }

    int position(const List &face, int vertex) const {
        for (int i = 0; i < int(face.size()); i++) {
            if (origin(block, face[i]) == vertex) {
                return i;
            }
        }
        Common().require(false, "vertex missing from face");
        return -1;
    }

    void split(int f, const List &path) {
        int u = origin(block, path.front()), v = origin(block, path.back() ^ 1);
        int j = position(faces[f], u);
        int n = int(faces[f].size());
        List face;
        for (int i = 0; i < n; i++) {
            face.push_back(faces[f][(j + i) % n]);
        }
        int k = position(face, v);
        List other = path;
        for (int i = k; i < int(face.size()); i++) {
            other.push_back(face[i]);
        }
        face.resize(k);
        for (int d : reversePath(path)) {
            face.push_back(d);
        }
        faces[f] = face;
        faces.push_back(other);
        place(path);
    }

    Groups embed() {
        a = block.adjacency();
        placed.assign(block.size(), 0);
        in.assign(block.order(), 0);
        left = block.size();
        Edge e = block.edge(0);
        List edges = Common().range(block.size());
        edges.erase(edges.begin());
        List cycle = route(edges, e.v, e.u);
        cycle.push_back(0);
        place(cycle);
        faces = {cycle, reversePath(cycle)};
        while (left) {
            std::vector<PlanarSegment> parts = segments();
            int k = 0;
            for (int i = 0; i < int(parts.size()); i++) {
                if (parts[i].allowed.empty()) {
                    return {};
                }
                if (parts[i].allowed.size() == 1) {
                    k = i;
                }
            }
            const PlanarSegment &b = parts[k];
            Common().require(b.contacts.size() >= 2, "invalid block");
            split(b.allowed.front(), route(b.edges, b.contacts[0], b.contacts[1]));
        }
        return faces;
    }

public:
    Embedding run(const Graph &g) {
        g.undirected();
        block = Graph();
        faces.clear();
        DFSBlk search;
        Blocks blocks = search.run(g);
        List rotation(2 * g.size(), -1), anchor(g.order(), -1), local(g.order(), -1);
        DisjointSet components(g.order());
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            components.merge(e.u, e.v);
        }
        for (std::size_t b = 0; b < blocks.edges.size(); b++) {
            const List &ids = blocks.edges[b];
            if (ids.empty()) {
                continue;
            }
            const List &vertices = blocks.vertices[b];
            for (int i = 0; i < int(vertices.size()); ++i) {
                local[vertices[i]] = i;
            }
            Groups boundaries;
            if (ids.size() == 1 && vertices.size() == 1) {
                boundaries = {{0}, {1}};
            } else if (ids.size() == 1) {
                boundaries = {{0, 1}};
            } else {
                block = Graph(int(vertices.size()));
                for (int id : ids) {
                    Edge e = g.edge(id);
                    block.addEdge(local[e.u], local[e.v]);
                }
                boundaries = embed();
                if (boundaries.empty()) {
                    return {};
                }
            }

            for (const List &face : boundaries) {
                for (std::size_t i = 0; i < face.size(); i++) {
                    int x = globalDart(ids, face[i]);
                    int y = globalDart(ids, face[(i + 1) % face.size()]);
                    rotation[x ^ 1] = y;
                }
            }
            for (int id : ids) {
                Edge e = g.edge(id);
                local[e.u] = 2 * id;
                local[e.v] = 2 * id + 1;
            }
            for (int u : vertices) {
                if (anchor[u] >= 0) {
                    std::swap(rotation[anchor[u]], rotation[local[u]]);
                } else {
                    anchor[u] = local[u];
                }
            }
        }
        Embedding r{true, Groups(1), List(2 * g.size(), -1)};
        List outer(g.order());
        for (int d = 0; d < 2 * g.size(); d++) {
            if (r.faceOf[d] >= 0) {
                continue;
            }
            int root = components.find(origin(g, d)), f = 0;
            if (outer[root]) {
                f = int(r.faces.size());
                r.faces.push_back({});
            }
            outer[root] = 1;
            int x = d;
            do {
                r.faces[f].push_back(x);
                r.faceOf[x] = f;
                x = rotation.at(x ^ 1);
            } while (x != d);
        }
        return r;
    }
};
}
