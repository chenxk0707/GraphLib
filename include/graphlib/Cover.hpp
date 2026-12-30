#pragma once
#include "Matching.hpp"

namespace graphlib {
class Cover {
    void removeVertex(const Graph &g, int u, List &active, List &degree) {
        if (!active[u]) {
            return;
        }
        active[u] = 0;
        for (int id : g.incident(u)) {
            degree[g.edge(id).other(u)]--;
        }
    }

    List greedy(const Graph &g, bool maximumDegree) {
        g.simple();
        List active(g.order(), 1), answer;
        List degree = g.degrees();
        while (true) {
            int best = -1;
            for (int i = 0; i < g.order(); ++i) {
                if (!active[i]) {
                    continue;
                }
                if (best < 0) {
                    best = i;
                } else if (maximumDegree && degree[i] > degree[best]) {
                    best = i;
                } else if (!maximumDegree && degree[i] < degree[best]) {
                    best = i;
                }
            }
            if (best < 0) {
                break;
            }
            answer.push_back(best);
            removeVertex(g, best, active, degree);
            for (int id : g.incident(best)) {
                removeVertex(g, g.edge(id).other(best), active, degree);
            }
        }
        return answer;
    }

public:
    List minimumEdgeCover(const Graph &g) {
        g.loopless();
        Blossom blossom;
        Matching best = blossom.run(g);
        return completeEdgeCover(g, best.edges(g));
    }

    List completeEdgeCover(const Graph &g, List ids) {
        List used(g.order());
        for (int id : ids) {
            Edge e = g.edge(id);
            used[e.u] = used[e.v] = 1;
        }
        for (int u = 0; u < g.order(); u++) {
            if (!used[u]) {
                Common().require(g.degree(u) > 0, "isolated vertex");
                ids.push_back(g.incident(u).front());
            }
        }
        return ids;
    }

    List maximalMatching(const Graph &g) {
        g.undirected();
        g.loopless();
        List used(g.order()), answer;
        for (int id = 0; id < g.size(); id++) {
            Edge e = g.edge(id);
            if (!used[e.u] && !used[e.v]) {
                used[e.u] = used[e.v] = 1;
                answer.push_back(id);
            }
        }
        return answer;
    }

    List independent(const Graph &g) { return greedy(g, false); }

    List vertexCover(const Graph &g) {
        return endpoints(g, maximalMatching(g));
    }

    List endpoints(const Graph &g, const List &ids) {
        List result;
        for (int i : ids) {
            Edge e = g.edge(i);
            result.push_back(e.u);
            result.push_back(e.v);
        }
        return result;
    }

    List dominating(const Graph &g) { return greedy(g, true); }
};
}
