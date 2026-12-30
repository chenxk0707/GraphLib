#include "GraphLib.hpp"
#include <chrono>
#include <fstream>
#include <sstream>
#include <string>

using namespace graphlib;
using namespace std;

namespace {
const vector<string> names = {"退出",       "图的表示与运算",  "连通与遍历",
                              "圈与遍历",   "连通度与块",      "匹配",
                              "单源最短路", "全源最短路",      "生成树与中国邮递员",
                              "有向图",     "最大流与最小割",  "独立、覆盖与支配",
                              "染色",       "可平面性与对偶图"};

void printLabel(const string &label, bool empty) {
    cout << label << "  ";
    if (empty) {
        cout << "(空)";
    }
}

void print(const string &label, const Costs &row) {
    printLabel(label, row.empty());
    for (Weight x : row) {
        if (x == INF) {
            cout << " INF";
        } else {
            cout << " " << x;
        }
    }
    cout << "\n";
}

void print(const string &label, const List &row) {
    printLabel(label, row.empty());
    for (int x : row) {
        cout << " " << x;
    }
    cout << "\n";
}

void printGroups(const string &label, const Groups &rows) {
    for (size_t i = 0; i < rows.size(); i++) {
        print(label + to_string(i), rows[i]);
    }
}

string yes(bool ok) {
    return ok ? "是" : "否";
}

void unavailable(const string &name, const invalid_argument &ex) {
    cout << name << " 无可用结果 (" << ex.what() << ")\n";
}

Graph sample(int topic) {
    Graph g(6, topic == 6 || topic == 9 || topic == 10);
    vector<Edge> e;
    if (topic == 3 || topic == 5 || topic == 12) {
        e = {{0, 3}, {0, 4}, {0, 5}, {1, 3}, {1, 4}, {2, 3}, {2, 5}};
    } else if (topic == 6 || topic == 7 || topic == 8) {
        e = {{0, 1, 4}, {0, 2, 2}, {2, 1, 1}, {1, 3, 5}, {2, 3, 9}, {3, 4, 3}, {4, 5, 1}};
    } else if (topic == 10) {
        e = {{0, 1, 16}, {0, 2, 13}, {1, 2, 10}, {2, 1, 4},  {1, 3, 12},
             {3, 2, 9},  {2, 4, 14}, {4, 3, 7},  {3, 5, 20}, {4, 5, 4}};
    } else {
        e = {{0, 1}, {1, 2}, {2, 0}, {2, 3}, {3, 4}, {4, 5}, {5, 3}};
    }
    for (Edge edge : e) {
        g.addEdge(edge.u, edge.v, edge.w);
    }
    return g;
}

void benchmark() {
    using Clock = chrono::steady_clock;
    cout << "\n图存储对比   400 个顶点   8000 条边   160000 次查询\n";
    for (bool useMatrix : {false, true}) {
        Clock::time_point begin = Clock::now();
        Graph g(400, false, useMatrix);
        for (int i = 0; i < 400; i++) {
            for (int k = 1; k <= 20; k++) {
                g.addEdge(i, (i + k) % 400);
            }
        }
        Clock::time_point built = Clock::now();
        int found = 0;
        for (int i = 0; i < 400; i++) {
            for (int j = 0; j < 400; j++) {
                found += g.adjacent(i, j);
            }
        }
        Clock::time_point end = Clock::now();
        cout << (useMatrix ? "二维数组" : "邻接表") << "   建图 "
             << chrono::duration<double, milli>(built - begin).count() << " ms   查边 "
             << chrono::duration<double, milli>(end - built).count() << " ms   命中 " << found << "\n";
    }
}

void showSingleSource(const string &name, const Paths &p, int t) {
    if (p.negativeCycle) {
        cout << name << " 检出源点可达的负环\n";
        return;
    }
    print(name + " 距离", p.distance);
    print("到 " + to_string(t) + " 的路径", p.path(t));
}

void single(const Graph &g, int s, int t) {
    Dijkstra dijkstra;
    BellmanFord bellman;
    DAGShortestPath dag;
    try {
        showSingleSource("Dijkstra", dijkstra.run(g, s), t);
    } catch (const invalid_argument &ex) {
        unavailable("Dijkstra", ex);
    }
    try {
        showSingleSource("Bellman-Ford", bellman.run(g, s), t);
    } catch (const invalid_argument &ex) {
        unavailable("Bellman-Ford", ex);
    }
    try {
        showSingleSource("DAG", dag.run(g, s), t);
    } catch (const invalid_argument &ex) {
        unavailable("DAG", ex);
    }
    if (!g.directed()) {
        return;
    }
    try {
        DifferenceConstraints constraints(g.order());
        for (int i = 0; i < g.size(); i++) {
            Edge e = g.edge(i);
            constraints.add(e.u, e.v, e.w);
        }
        print("差分约束可行解", constraints.solve());
    } catch (const invalid_argument &ex) {
        unavailable("差分约束", ex);
    }
}

void showDistances(const string &name, const AllPaths &p, int s, int t) {
    cout << name << "\n";
    for (const Costs &row : p.distance) {
        print("", row);
    }
    print("查询路径", p.path(s, t));
}

void allPairs(const Graph &g, int s, int t) {
    MatrixPaths slow(false);
    MatrixPaths fast(true);
    FloydWarshall floyd;
    Johnson johnson;
    try {
        showDistances("逐次扩展", slow.run(g), s, t);
    } catch (const invalid_argument &ex) {
        unavailable("逐次扩展", ex);
    }
    try {
        showDistances("重复平方", fast.run(g), s, t);
    } catch (const invalid_argument &ex) {
        unavailable("重复平方", ex);
    }
    try {
        showDistances("Floyd-Warshall", floyd.run(g), s, t);
    } catch (const invalid_argument &ex) {
        unavailable("Floyd-Warshall", ex);
    }
    try {
        showDistances("Johnson", johnson.run(g), s, t);
    } catch (const invalid_argument &ex) {
        unavailable("Johnson", ex);
    }
    printGroups("传递闭包第 ", floyd.closure(g));
}

void showGraph(const Graph &g) {
    print("度数", g.degrees());
    if (!g.directed()) {
        try {
            g.simple();
            GraphPair graphs(g.order());
            vector<Pair> edges;
            for (int i = 0; i < g.size(); i++) {
                Edge e = g.edge(i);
                edges.push_back({e.u, e.v});
            }
            graphs.toggle_edges(1, edges);
            graphs.toggle_edges(2, edges);
            graphs.complement(2);
            pair<long long, long long> counts = graphs.intersection_union_edge_counts();
            cout << "补图边数 " << graphs.edge_counts().second << "   交集边数 " << counts.first
                 << "   并集边数 " << counts.second << "\n";
        } catch (const invalid_argument &ex) {
            unavailable("集合运算", ex);
        }
    }
    benchmark();
}

void showTraversal(const Graph &g, int s, int t) {
    DFS dfs;
    BFS bfs;
    SearchResult d = dfs.run(g, s);
    SearchResult b = bfs.run(g, s);
    print("DFS", d.order);
    print("DFS 父顶点", d.parent);
    print("BFS", b.order);
    print("BFS 距离", b.depth);
    print("最短路", b.path(t));
    if (g.directed()) {
        return;
    }
    if (s == 0 && int(d.order.size()) == g.order()) {
        print("连通分支 0", d.order);
    } else {
        printGroups("连通分支 ", dfs.components(g));
    }
}

void showTrails(const Graph &g) {
    Trees trees;
    Fleury fleury;
    Hierholzer hierholzer;
    Hamilton hamilton;
    bool forest = trees.forest(g);
    bool tree = forest && g.order() > 0 && g.size() == g.order() - 1;
    Bipartition b(g);
    bool bipartite = b.valid();
    cout << "树 " << yes(tree) << "   森林 " << yes(forest) << "   二分图 " << yes(bipartite) << "\n";
    if (bipartite) {
        print("二分侧别", b.side);
    }
    Euler e(g);
    bool exists = e.exists();
    cout << "欧拉迹 " << yes(exists) << "   欧拉回路 " << yes(e.circuit()) << "\n";
    if (exists) {
        print("Fleury", fleury.run(e).vertices);
        print("Hierholzer", hierholzer.run(e).vertices);
    }
    try {
        bool dirac = hamilton.dirac(g);
        bool ore = hamilton.ore(g);
        cout << "Dirac 条件 " << yes(dirac) << "   Ore 条件 " << yes(ore) << "\n";
    } catch (const invalid_argument &ex) {
        unavailable("哈密尔顿充分条件", ex);
    }
}

void showConnectivity(const Graph &g) {
    DFSBlk search;
    Connectivity connectivity;
    Blocks r = search.run(g);
    print("割点", r.cuts);
    print("桥的边号", r.bridges);
    printGroups("块的顶点 ", r.vertices);
    cout << "块–割点图边数 " << r.blockCutTree().size() << "   点连通度 " << connectivity.vertex(g)
         << "   边连通度 " << connectivity.edge(g) << "\n";
}

void showMatching(const Graph &g, const string &name, const Matching &m) {
    List ids = m.edges(g);
    print(name + " 匹配边号", ids);
    cout << "匹配数 " << ids.size() << "   完美匹配 " << yes(2 * int(ids.size()) == g.order()) << "\n";
}

void showMatchings(const Graph &g) {
    Hungarian hungarian;
    HopcroftKarp hk;
    FordFulkerson flow;
    Blossom blossom;
    Bipartition b(g);
    if (b.valid()) {
        showMatching(g, "Hungarian", hungarian.run(b));
        showMatching(g, "Hopcroft-Karp", hk.run(b));
        showMatching(g, "最大流归约", flow.bipartite(b));
    }
    showMatching(g, "Blossom", blossom.run(g));
}

void showWeighted(const Graph &g) {
    Prim prim;
    Kruskal kruskal;
    EdmondsJohnson postman;
    try {
        SpanningTree p = prim.run(g);
        SpanningTree k = kruskal.run(g);
        print("Prim 边号", p.edges);
        print("Kruskal 边号", k.edges);
        cout << "总权值 " << p.weight << " / " << k.weight << "\n";
        SpanningTree largest = prim.maximum(g);
        print("最大生成树边号", largest.edges);
        cout << "最大生成树总权值 " << largest.weight << "\n";
    } catch (const invalid_argument &ex) {
        unavailable("最小生成树", ex);
    }
    try {
        PostmanRoute r = postman.run(g);
        print("邮递闭合路线", r.tour.vertices);
        print("经过的边号", r.tour.edges);
        cout << "总长度 " << r.cost << "\n";
    } catch (const invalid_argument &ex) {
        unavailable("中国邮递员", ex);
    }
}

void showDirected(const Graph &g) {
    StrongOrientation orientation;
    Tarjan tarjan;
    if (!g.directed()) {
        Graph d = orientation.run(g);
        cout << "强连通定向\n";
        d.write(cout);
        return;
    }
    StrongResult r = tarjan.run(g);
    printGroups("强连通分支 ", r.components);
    bool strong = r.strong();
    cout << "弱连通 " << yes(strong || tarjan.weak(g)) << "   强连通 " << yes(strong)
         << "\n浓缩图\n";
    r.condensed.write(cout);
}

void showFlow(const Graph &g, int s, int t) {
    Dinic dinic;
    FlowResult f = dinic.run(g, s, t);
    cout << "最大流 " << f.value << "   最小割容量 " << f.cut << "\n";
    print("各弧流量", f.flow);
    print("源侧标记", f.sourceSide);
}

void showCovers(const Graph &g) {
    Blossom blossom;
    Cover cover;
    List best = blossom.run(g).edges(g);
    print("最大边独立集", best);
    g.loopless();
    try {
        print("最小边覆盖", cover.completeEdgeCover(g, best));
    } catch (const invalid_argument &ex) {
        unavailable("最小边覆盖", ex);
    }
    List ids = cover.maximalMatching(g);
    print("边支配近似", ids);
    print("点独立近似", cover.independent(g));
    print("点覆盖近似", cover.endpoints(g, ids));
    print("点支配近似", cover.dominating(g));
}

void showColors(const Graph &g) {
    DCEC dcec;
    MisraGries misra;
    GreedyColoring greedy;
    cout << "最大度 " << g.delta() << "\n";
    try {
        print("DCEC 边颜色", dcec.run(g).color);
    } catch (const invalid_argument &ex) {
        unavailable("DCEC", ex);
    }
    try {
        print("Misra-Gries 边颜色", misra.run(g).color);
    } catch (const invalid_argument &ex) {
        unavailable("Misra-Gries", ex);
    }
    print("贪心点颜色", greedy.run(g).color);
}

void showEmbedding(const Graph &g) {
    DMP dmp;
    Embedding p = dmp.run(g);
    cout << "可平面 " << yes(p.planar) << "\n";
    if (p.planar) {
        Graph dual = p.dual();
        printGroups("面边界半边编号 ", p.faces);
        print("面颜色", p.faceColoring(dual).color);
        cout << "对偶图\n";
        dual.write(cout);
    }
}

void show(int topic, const Graph &g, int s, int t) {
    cout << "\n[" << topic << "] " << names.at(topic) << "    " << g.order() << " 个顶点    "
         << g.size() << " 条边    " << (g.directed() ? "有向" : "无向") << "\n";
    for (int i = 0; i < g.size(); i++) {
        Edge e = g.edge(i);
        cout << "#" << i << "  " << e.u << (g.directed() ? " -> " : " -- ") << e.v << "   " << e.w
             << "\n";
    }
    if (topic == 2 || topic == 6 || topic == 7 || topic == 10) {
        g.check(s);
        g.check(t);
        cout << "起点 " << s << "    终点 " << t << "\n";
    }
    switch (topic) {
    case 1:
        showGraph(g);
        break;
    case 2:
        showTraversal(g, s, t);
        break;
    case 3:
        showTrails(g);
        break;
    case 4:
        showConnectivity(g);
        break;
    case 5:
        showMatchings(g);
        break;
    case 6:
        single(g, s, t);
        break;
    case 7:
        allPairs(g, s, t);
        break;
    case 8:
        showWeighted(g);
        break;
    case 9:
        showDirected(g);
        break;
    case 10:
        showFlow(g, s, t);
        break;
    case 11:
        showCovers(g);
        break;
    case 12:
        showColors(g);
        break;
    case 13:
        showEmbedding(g);
        break;
    default:
        Common().require(false, "unknown topic");
    }
}

int number(const string &text) {
    size_t pos = 0;
    int n = stoi(text, &pos);
    Common().require(pos == text.size(), "invalid number");
    return n;
}

Graph loadGraph(int topic, const vector<string> &args) {
    if (args.size() == 1) {
        return sample(topic);
    }
    Graph g;
    if (args[1] == "-") {
        g.read(cin);
        if (!cin.eof()) {
            string rest;
            getline(cin, rest);
        }
        return g;
    }
    ifstream file(args[1]);
    Common().require(bool(file), "file not found");
    g.read(file);
    return g;
}

void execute(const vector<string> &args) {
    if (args[0] == "all") {
        for (int i = 1; i < int(names.size()); i++) {
            Graph g = sample(i);
            show(i, g, 0, g.order() - 1);
        }
        return;
    }
    if (args[0] == "bench") {
        benchmark();
        return;
    }
    int topic = number(args[0]);
    Common().require(topic > 0 && topic < int(names.size()) && args.size() <= 4,
                     "usage: topic [file|- [s [t]]]");
    Graph g = loadGraph(topic, args);
    int s = args.size() > 2 ? number(args[2]) : 0;
    int t = args.size() > 3 ? number(args[3]) : g.order() - 1;
    show(topic, g, s, t);
}

int runCommand(const vector<string> &args) {
    try {
        execute(args);
        return 0;
    } catch (const exception &e) {
        cerr << "错误  " << e.what() << "\n";
        return 1;
    }
}
}

int main(int argc, char **argv) {
    if (argc > 1) {
        return runCommand(vector<string>(argv + 1, argv + argc));
    }
    cout << "GraphLib   图论与算法   C++17\n";
    for (size_t i = 1; i < names.size(); i++) {
        cout << i << "  " << names[i] << "\n";
    }
    cout << "all  全部模块    bench  存储计时    0  退出\n"
         << "输入编号使用内置图，或输入 编号 [文件路径或 - [起点 [终点]]]\n";
    string line;
    while (cout << "\nGraphLib > " && getline(cin, line)) {
        istringstream ss(line);
        vector<string> args;
        string word;
        while (ss >> word) {
            args.push_back(word);
        }
        if (args.empty()) {
            continue;
        }
        if (args[0] == "0") {
            break;
        }
        runCommand(args);
        if (cin.fail() && !cin.eof()) {
            cin.clear();
            string rest;
            getline(cin, rest);
        }
    }
    return 0;
}
