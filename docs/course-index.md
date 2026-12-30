# 教材与接口索引

[返回 README](../README.md) · [公共头文件](../include/GraphLib.hpp)

CH 指程龚《图论与算法》2024 年第 1 版，TC 指《算法导论》第三版。页码均为印刷页码。

## CH 的 31 段编号伪代码

| 课次 | 算法号 | 页 | 任务 | 实现位置 |
|---|---|---:|---|---|
| 3-2 | 2.1 | 15 | DFS | [`DFS` 的 `run` → `Traversal` 的 `visit`](../include/graphlib/Traversal.hpp) |
| 3-2 | 2.2 | 19 | DFSCV | [`DFSBlk` 的 `run` 的 `cuts`](../include/graphlib/Traversal.hpp) |
| 3-2 | 2.3 | 25 | BFS | [`BFS` 的 `run` → `Traversal` 的 `walk`](../include/graphlib/Traversal.hpp) |
| 3-3 | 3.1 | 36 | DFSBpt | [`DFSBpt` 的 `run`](../include/graphlib/Traversal.hpp) |
| 3-3 | 3.2 | 40 | Fleury | [`Fleury` 的 `run`](../include/graphlib/Euler.hpp) |
| 3-3 | 3.3 | 42 | Hierholzer | [`Hierholzer` 的 `run`](../include/graphlib/Euler.hpp) |
| 3-4 | 4.1 | 49 | DFSBlk | [`DFSBlk` 的 `run` → `dfs`、`finish`、`emit`](../include/graphlib/Traversal.hpp) |
| 3-5 | 5.1 | 60 | 匈牙利算法 | [`Hungarian` 的 `run`](../include/graphlib/Matching.hpp) |
| 3-5 | 5.2 | 61 | DFSAP | [`Hungarian` 的 `dfsAP`](../include/graphlib/Matching.hpp) |
| 3-5 | 5.3 | 63 | Hopcroft–Karp | [`HopcroftKarp` 的 `run`](../include/graphlib/Matching.hpp) |
| 3-5 | 5.4 | 64 | HKInit | [`HKPhase` 的 `bfs` 初始化部分](../include/graphlib/Matching.hpp) |
| 3-5 | 5.5 | 64 | HKBFS | [`HKPhase` 的 `bfs`](../include/graphlib/Matching.hpp) |
| 3-6 | 6.1 | 74 | Dijkstra | [`Dijkstra` 的 `run`](../include/graphlib/Shortest.hpp) |
| 3-8 | 6.2 | 78 | Prim | [`Prim` 的 `run`](../include/graphlib/Weighted.hpp) |
| 3-8 | 6.3 | 80 | Kruskal | [`Kruskal` 的 `run`](../include/graphlib/Weighted.hpp) |
| 3-8 | 6.4 | 84 | Edmonds–Johnson | [`EdmondsJohnson` 的 `run`](../include/graphlib/Weighted.hpp) |
| 3-9 | 7.1 | 99 | 强连通定向 | [`StrongOrientation` 的 `run`](../include/graphlib/Traversal.hpp) |
| 3-9 | 7.2 | 100 | Tarjan 强连通分支算法 | [`Tarjan` 的 `run`](../include/graphlib/Traversal.hpp) |
| 3-9 | 7.3 | 101 | DFSSCC | [`Tarjan` 的 `dfsSCC`](../include/graphlib/Traversal.hpp) |
| 3-10 | 7.4 | 110 | Ford–Fulkerson | [`FordFulkerson` 的 `run` → `augment`](../include/graphlib/Flow.hpp) |
| 3-11 | 8.1 | 118 | 最小边覆盖集 | [`Cover` 的 `minimumEdgeCover`](../include/graphlib/Cover.hpp) |
| 3-11 | 8.2 | 120 | 极大边独立集 | [`Cover` 的 `maximalMatching`](../include/graphlib/Cover.hpp) |
| 3-11 | 8.3 | 126 | 最大点独立集近似 | [`Cover` 的 `independent`](../include/graphlib/Cover.hpp) |
| 3-11 | 8.4 | 129 | 最小点覆盖集近似 | [`Cover` 的 `vertexCover`](../include/graphlib/Cover.hpp) |
| 3-11 | 8.5 | 130 | 最小点支配集近似 | [`Cover` 的 `dominating`](../include/graphlib/Cover.hpp) |
| 3-12 | 9.1 | 136 | DCEC | [`DCEC` 的 `run`](../include/graphlib/Coloring.hpp) |
| 3-12 | 9.2 | 137 | MDMatching | [`MDMatching` 的 `run`](../include/graphlib/Coloring.hpp) |
| 3-12 | 9.3 | 138 | EulerPartition | [`EulerPartition` 的 `run`](../include/graphlib/Coloring.hpp) |
| 3-12 | 9.4 | 140 | Misra–Gries | [`MisraGries` 的 `run`](../include/graphlib/Coloring.hpp) |
| 3-12 | 9.5 | 147 | 贪心点染色 | [`GreedyColoring` 的 `run`](../include/graphlib/Coloring.hpp) |
| 3-13 | 10.1 | 155 | DMP | [`DMP` 的 `run`](../include/graphlib/Planarity.hpp) |

## CH 正文、归约与辅助过程

| 内容 | 实现位置 |
|---|---|
| 图运算、两种存储 | [Graph](../include/graphlib/Graph.hpp)、[存储计时](../app/main.cpp) |
| 树与森林、BFS 二分性、哈密尔顿归约、块–割点图 | [Trees、Bipartition、Hamilton、Blocks](../include/graphlib/Traversal.hpp) |
| 点连通度、边连通度、不交路径数 | [Connectivity](../include/graphlib/Flow.hpp) |
| HKPaths、花算法、完美匹配判定 | [HKPhase 的 dfs、Blossom、Matching](../include/graphlib/Matching.hpp) |
| 一般图最小权完美匹配 | [MinWeightPerfect、Pairing](../include/graphlib/Perfect.hpp) |
| 浓缩图、强弱连通 | [Tarjan](../include/graphlib/Traversal.hpp) |
| 残量网络、最小割、超源超汇、最大流求匹配 | [FordFulkerson](../include/graphlib/Flow.hpp) |
| 最小边支配近似 | [Cover 的 maximalMatching](../include/graphlib/Cover.hpp) |
| 面边界、对偶图和面染色 | [Embedding](../include/graphlib/Planarity.hpp) |

## 作业扩展接口

| 任务 | 实现位置 |
|---|---|
| 两张图动态取补与交并计数 | [GraphPair](../include/graphlib/Graph.hpp) |
| 最大生成树 | [Prim 的 maximum](../include/graphlib/Weighted.hpp) |
| 分层网络最大流 | [Dinic 的 run](../include/graphlib/Flow.hpp) |

## TC 第 24、25 章

全部位于 [Shortest.hpp](../include/graphlib/Shortest.hpp)。

| 页 | 算法或应用 | 类或方法 |
|---|---|---|
| 648～649 | 初始化、松弛 | Paths 构造函数、relax |
| 651 | Bellman–Ford | BellmanFord |
| 655 | DAG 最短路 | DAGShortestPath |
| 658 | Dijkstra | Dijkstra |
| 664 起 | 差分约束 | DifferenceConstraints |
| 685 | 路径还原 | AllPaths 的 path |
| 688～691 | 最小加法积、逐次扩展、重复平方 | MatrixPaths 的 extend 和 run |
| 695、698 | Floyd–Warshall、传递闭包 | FloydWarshall 的 run 和 closure |
| 704 | Johnson | Johnson |

## 课表 OJ 对照

只统计截图中明确写出的 CH 题号，按教材章次归类。练习编号和算法编号分开使用。

| CH 练习 | 对应内容 |
|---|---|
| 1.5、1.6、1.9、1.10 | 两种图存储、操作耗时比较、两类导出子图、图运算 |
| 2.9、2.15 | 非连通图割点、两点间最短路 |
| 3.14、3.22 | 一般图二分性、欧拉迹判定与输出 |
| 4.2 | 对所有图求块 |
| 5.2、5.3 | 匈牙利、Hopcroft–Karp |
| 6.1、6.2、6.4 | 赋权图存储与修改、Dijkstra、Prim 与 Kruskal |
| 7.3、7.11、7.23 | 有向图存储、Tarjan 强连通分支、Ford–Fulkerson |
| 8.3、8.4 | 最小边覆盖、最小边支配近似 |
| 9.3、9.4 | 二分图分治边染色、Misra–Gries |
| 10.5 | 对所有图判定可平面性 |

共 22 道 CH 练习。另有 OJ 明确点名的 Floyd–Warshall 和 Johnson，以及面向对象练习。
