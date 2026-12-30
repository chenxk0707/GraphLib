#pragma once
#include <algorithm>
#include <climits>
#include <cstddef>
#include <functional>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace graphlib {
using Weight = long long;
using List = std::vector<int>;
using Groups = std::vector<List>;
using Costs = std::vector<Weight>;
using Matrix = std::vector<Costs>;
using Pair = std::pair<int, int>;
using HeapEntry = std::pair<Weight, int>;
using MinHeap = std::priority_queue<HeapEntry, std::vector<HeapEntry>, std::greater<HeapEntry>>;
const Weight INF = LLONG_MAX / 4;

class Common {
public:
    void require(bool condition, const std::string &message) const {
        if (!condition) {
            throw std::invalid_argument(message);
        }
    }

    Weight plusCost(Weight a, Weight b) const {
        if (a == INF || b == INF) {
            return INF;
        }
        if (a + b >= INF || a + b <= -INF) {
            throw std::overflow_error("weight outside supported range");
        }
        return a + b;
    }

    List range(int n) const {
        List a(n);
        for (int i = 0; i < n; i++) {
            a[i] = i;
        }
        return a;
    }

    List restore(const List &parent, int s, int t) const {
        require(s >= 0 && s < int(parent.size()) && t >= 0 && t < int(parent.size()),
                "invalid endpoint");
        List path;
        for (int v = t; v != -1; v = parent.at(v)) {
            path.push_back(v);
            if (v == s) {
                std::reverse(path.begin(), path.end());
                return path;
            }
            if (path.size() > parent.size()) {
                throw std::logic_error("cyclic path");
            }
        }
        return {};
    }
};
}
