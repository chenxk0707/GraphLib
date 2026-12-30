#pragma once
#include "Common.hpp"

namespace graphlib {
struct Pairing {
    Weight cost;
    std::vector<Pair> pairs;
};

struct MatchingLink {
    int u = 0, v = 0;
};

class MinWeightPerfect {
    const int Unseen = 0, Outer = 1, Inner = 2;
    Matrix weight;
    int n, top;
    List root, mate, parent;
    Groups ring, child;
    List state;
    Costs dual;
    std::vector<std::vector<MatchingLink>> link;

    Weight slack(MatchingLink e) const {
        Weight w = weight[e.u - 1][e.v - 1];
        Weight x = Common().plusCost(w, -dual[e.u]);
        Weight y = Common().plusCost(w, -dual[e.v]);
        return Common().plusCost(x, y);
    }

    void assignRoot(int x, int b) {
        root[x] = b;
        for (int y : ring[x]) {
            assignRoot(y, b);
        }
    }

    int orient(int b, int entry) {
        int k = 0;
        int len = int(ring[b].size());
        while (k < len && ring[b][k] != entry) {
            k++;
        }
        Common().require(k < len, "invalid blossom entry");
        if (k % 2) {
            std::reverse(ring[b].begin() + 1, ring[b].end());
            k = len - k;
        }
        return k;
    }

    void pairTo(int x, int y) {
        MatchingLink e = link[x][y];
        Common().require(e.u != 0, "missing tight edge");
        mate[x] = e.v;
        if (x <= n) {
            return;
        }
        int a = child[x][e.u];
        int k = orient(x, a);
        for (int i = 0; i < k; i++) {
            pairTo(ring[x][i], ring[x][i ^ 1]);
        }
        pairTo(a, y);
        std::rotate(ring[x].begin(), ring[x].begin() + k, ring[x].end());
    }

    void augment(int x, int y) {
        while (x) {
            int inner = root[mate[x]];
            pairTo(x, y);
            if (!inner) {
                break;
            }
            int prev = root[parent[inner]];
            pairTo(inner, prev);
            x = prev;
            y = inner;
        }
    }

    int ancestor(int x, int y) const {
        List seen(top + 1);
        while (x || y) {
            if (x) {
                if (seen[x]) {
                    return x;
                }
                seen[x] = 1;
                x = root[mate[x]];
                if (x) {
                    x = root[parent[x]];
                }
            }
            std::swap(x, y);
        }
        return 0;
    }

    void appendBranch(int b, int u, int base) {
        while (u != base) {
            int v = root[mate[u]];
            ring[b].push_back(u);
            ring[b].push_back(v);
            u = root[parent[v]];
        }
    }

    void contract(int x, int y, int base) {
        int b = n + 1;
        while (b <= top && root[b]) {
            ++b;
        }
        if (b > top) {
            ++top;
        }
        state[b] = Outer;
        dual[b] = 0;
        mate[b] = mate[base];
        ring[b] = {base};
        appendBranch(b, x, base);
        std::reverse(ring[b].begin() + 1, ring[b].end());
        appendBranch(b, y, base);
        assignRoot(b, b);
        for (int i = 1; i <= top; ++i) {
            link[i][b] = link[b][i] = {};
        }
        std::fill(child[b].begin(), child[b].end(), 0);
        for (int j : ring[b]) {
            for (int i = 1; i <= top; i++) {
                if (!root[i] || root[i] == b) {
                    continue;
                }
                MatchingLink e = link[j][i];
                if (e.u && (!link[b][i].u || slack(e) < slack(link[b][i]))) {
                    link[b][i] = e;
                    link[i][b] = {e.v, e.u};
                }
            }
            for (int i = 1; i <= n; i++) {
                if (child[j][i]) {
                    child[b][i] = j;
                }
            }
        }
    }

    void expand(int b) {
        for (int x : ring[b]) {
            assignRoot(x, x);
        }
        int entry = child[b][link[b][parent[b]].u];
        int k = orient(b, entry);
        for (int i = 0; i < k; i += 2) {
            int x = ring[b][i], y = ring[b][i + 1];
            state[x] = Inner;
            state[y] = Outer;
            parent[x] = link[y][x].u;
        }
        state[entry] = Inner;
        parent[entry] = parent[b];
        for (int i = k + 1; i < int(ring[b].size()); i++) {
            state[ring[b][i]] = Unseen;
        }
        root[b] = 0;
    }

    Weight nextStep(int &x, int &y, int &opening) const {
        Weight step = INF;
        for (int b = n + 1; b <= top; b++) {
            if (root[b] == b && state[b] == Inner && dual[b] / 2 < step) {
                step = dual[b] / 2;
                opening = b;
            }
        }
        for (int i = 1; i <= top; i++) {
            if (root[i] != i || state[i] != Outer) {
                continue;
            }
            for (int j = 1; j <= top; j++) {
                if (i == j || root[j] != j || state[j] == Inner || !link[i][j].u) {
                    continue;
                }
                Weight d = slack(link[i][j]);
                if (state[j] == Outer) {
                    d /= 2;
                }
                if (d < step) {
                    step = d;
                    x = i;
                    y = j;
                    opening = 0;
                }
            }
        }
        return step;
    }

    void updateDual(Weight step) {
        for (int i = 1; i <= n; i++) {
            if (state[root[i]] == Outer) {
                dual[i] = Common().plusCost(dual[i], step);
            } else if (state[root[i]] == Inner) {
                dual[i] = Common().plusCost(dual[i], -step);
            }
        }
        for (int b = n + 1; b <= top; b++) {
            if (root[b] == b && state[b] != Unseen) {
                dual[b] = Common().plusCost(dual[b], state[b] == Outer ? 2 * step : -2 * step);
            }
        }
    }

    bool phase() {
        for (int x = 1; x <= top; x++) {
            if (root[x] == x) {
                state[x] = mate[x] ? Unseen : Outer;
                parent[x] = 0;
            }
        }
        while (true) {
            int x = 0, y = 0, opening = 0;
            Weight step = nextStep(x, y, opening);
            if (step == INF) {
                return false;
            }
            Common().require(step >= 0, "negative dual step");
            updateDual(step);
            if (opening) {
                expand(opening);
                continue;
            }
            if (state[y] == Unseen) {
                parent[y] = link[x][y].u;
                state[y] = Inner;
                state[root[mate[y]]] = Outer;
                continue;
            }
            int base = ancestor(x, y);
            if (!base) {
                augment(x, y);
                augment(y, x);
                return true;
            }
            contract(x, y, base);
        }
    }

    void init(const Matrix &w) {
        weight = w;
        n = int(w.size());
        top = n;
        int m = 2 * n + 1;
        root.assign(m, 0);
        mate.assign(m, 0);
        parent.assign(m, 0);
        ring.assign(m, {});
        child.assign(m, List(n + 1));
        state.assign(m, Unseen);
        dual.assign(m, 0);
        link.assign(m, std::vector<MatchingLink>(m));
        Weight minimum = 0;
        for (int i = 1; i <= n; i++) {
            root[i] = i;
            child[i][i] = i;
            for (int j = 1; j <= n; j++) {
                if (i != j && w[i - 1][j - 1] != INF) {
                    link[i][j] = {i, j};
                    minimum = std::min(minimum, w[i - 1][j - 1]);
                }
            }
        }
        for (int i = 1; i <= n; i++) {
            dual[i] = minimum;
        }
    }

    Pairing solve() {
        for (int i = 0; i < n / 2; i++) {
            Common().require(phase(), "no perfect matching");
        }
        Pairing result{0, {}};
        for (int i = 1; i <= n; i++) {
            int j = mate[i];
            Common().require(j != 0 && mate[j] == i, "invalid matching");
            if (i < j) {
                result.pairs.push_back({i - 1, j - 1});
                result.cost = Common().plusCost(result.cost, weight[i - 1][j - 1]);
            }
        }
        return result;
    }

public:
    Pairing run(const Matrix &w) {
        Common().require(w.size() % 2 == 0, "even order required");
        for (const Costs &row : w) {
            Common().require(row.size() == w.size(), "square matrix required");
        }
        for (std::size_t i = 0; i < w.size(); i++) {
            for (std::size_t j = 0; j < i; j++) {
                Common().require(w[i][j] == w[j][i] && w[i][j] <= INF && w[i][j] > -INF,
                                 "invalid symmetric costs");
            }
        }
        init(w);
        return solve();
    }
};
}
