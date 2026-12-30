# GraphLib · 图论与算法

GraphLib 是一个 C++17 面向对象图算法库，采用纯头文件形式，仅依赖 C++ 标准库。算法按教学日历 3-1 至 3-13 组织。可查阅[教材与接口索引](docs/course-index.md)或直接打开[公共头文件](include/GraphLib.hpp)。

**AI 辅助说明**　[控制台应用 app/main.cpp](app/main.cpp) 由 AI 辅助完成，包括菜单交互、输入处理、算法调用和结果展示。

## 1. 编译与运行

需要支持 C++17 的编译器。脚本默认使用 `g++`，也可将环境变量 `CXX` 设置为兼容 g++ 命令行的编译器路径。源码和文档采用 UTF-8 编码。

### 运行脚本

在项目根目录执行下列命令。Windows 也可双击 `run.bat` 打开菜单。

| 操作 | Windows PowerShell | Linux 或兼容 Shell |
|---|---|---|
| 打开交互菜单 | `.\run.bat` | `sh run.sh` |
| 运行全部 13 个模块 | `.\run.bat all` | `sh run.sh all` |
| 只运行指定模块 | `.\run.bat 编号` | `sh run.sh 编号` |
| 比较两种图存储的建图和查边耗时 | `.\run.bat bench` | `sh run.sh bench` |
| 逐个检查全部头文件 | `.\run.bat --check` | `sh run.sh --check` |
| 编译并运行自备的单个源文件 | `.\run.bat "路径.cpp"` | `sh run.sh "路径.cpp"` |

运行应用时，脚本编译 `app/main.cpp` 并将参数传给 `build/graph_demo`（Windows 下为 `graph_demo.exe`）。编译成功后可以直接运行该程序，省去再次编译的时间。`--check` 会分别编译只包含一个头文件的输入，检查总入口和 12 个模块能否独立通过语法检查。每通过一个文件就输出文件名和 `OK`，全部通过后输出 `GraphLib headers OK`。此选项不运行算法。

菜单接受编号、`all` 和 `bench`，输入 `0` 退出。单个模块支持的参数格式为 `编号 [文件路径或 - [起点 [终点]]]`。只输入编号会使用该模块的内置图。指定文件时直接读取该文件，路径相对于当前工作目录。文件名含空格时请通过命令行传入带引号的路径。用 `-` 代替文件路径时，程序从标准输入按第 2 节的格式读图。起点默认取 0，终点默认取 n−1。

| 编号 | 功能 | 编号 | 功能 |
|---|---|---|---|
| 1 | 图的表示与运算、存储计时 | 8 | 最小、最大生成树与中国邮递员 |
| 2 | 连通与遍历 | 9 | 强连通分支、浓缩图与强连通定向 |
| 3 | 圈、二分图与欧拉迹 | 10 | 最大流与最小割 |
| 4 | 割点、桥、块与连通度 | 11 | 独立、覆盖与支配 |
| 5 | 匹配 | 12 | 点染色与边染色 |
| 6 | 单源最短路与差分约束 | 13 | 可平面性、面染色与对偶图 |
| 7 | 全源最短路与传递闭包 | | |

### 接入其他项目

复制整个 `include/` 目录，将其加入编译器的头文件搜索路径，并在调用方包含 `GraphLib.hpp` 或所需的模块头文件。复制时要保留 `graphlib/` 子目录。库内类型位于 `graphlib` 命名空间。传入自备的 `.cpp` 文件时，该文件需要定义 `main`。脚本将其编译为 `build/graph_program`，编译成功后运行并返回程序退出码。

### CMake

最低版本为 3.12。依次执行 `cmake -S . -B build` 和 `cmake --build build --config Release` 即可构建 `graph_demo`。上层项目也可以通过 `add_subdirectory` 引入库，使用 `target_link_libraries` 关联 `graphlib` 这个 `INTERFACE` 目标，获得头文件目录和 C++17 编译要求。

## 2. 数据约定

下文的简写假定已经引入 `graphlib` 和 `std` 命名空间。先用 `Graph g;` 建立空图，再用 `g.read(cin)` 读入、`g.write(cout)` 输出。两者使用同一种文本格式。第一行依次为顶点数 `n`、边数 `m`、方向标记 `d`。`d=0` 表示无向图，`d=1` 表示有向图。随后 m 行每行给出 `u v w`。无权边的 w 填 1，无向边只写一次。顶点从 0 到 n−1，边号按输入顺序从 0 开始。

算法结果中，距离 `INF` 代表不可达，搜索深度或父顶点 `-1` 表示尚未访问或无父顶点。`path` 对不可达点返回空序列，对起终点相同的合法查询返回单个顶点。颜色从 1 开始。最短路、生成树、匹配、欧拉迹和合法染色都可能有多个有效答案。等权边的输入顺序可能影响算法选出的具体边集。

## 3. 面向对象设计

### Graph 和具体算法类

库的使用方式分两步。先用 `Graph` 创建图，再把图交给具体算法。每个算法类都单独定义，类之间没有继承关系，类内部也没有定义其他类。

```text
Graph g
  ├── DFS                 深度优先遍历
  ├── BFS                 广度优先遍历
  ├── Dijkstra            非负权单源最短路
  ├── BellmanFord         允许负边的单源最短路
  ├── FloydWarshall       全源最短路
  └── 其他具体算法
```

图中各条分支表示同一张图可以交给哪些算法。每次调用只需选择其中一个。算法返回的 `SearchResult`、`Paths` 等对象保存计算结果，调用者可以直接读字段或查询路径。

算法和图是两个对象。以 Prim 为例，`Graph g(n);` 建一张有 n 个顶点的图。用 `g.addEdge(u,v,w)` 加入各条边后，声明 `Prim prim;`，再调用 `SpanningTree result = prim.run(g);`。`result.weight` 是总权值，`result.edges` 是选中的边号。下面用同样的方式写其他调用。

### 作业写法与库接口的对应关系

库里统一使用从 0 开始的顶点号和边号。原题若使用 1 到 n 的编号，读入时减 1，按原题格式输出时再加 1。各题的输入循环和打印操作放在调用端，算法类负责计算并返回结果。第 5 节列出了表中算法对象的声明。

| 作业中的写法 | 库里的入口 | 使用时注意 |
|---|---|---|
| `GraphPair` 的两个集合和取补标记 | `pairOfGraphs.toggle_edges`、`complement` | 图编号仍为 1 和 2，顶点编号从 0 开始 |
| `Graph` 的点边管理与导出子图 | `g.addVertex`、`addEdge`、`induced`、`edgeInduced` | `order()` 和 `size()` 分别返回点数和边数，导出子图紧凑编号 |
| 双栈求块 | `blocks.run(g)` | `vertices` 给出各块顶点，同时保留边号、割点和桥 |
| 二分图分层增广 | `hk.run(g)` | 建图时把两侧顶点放在同一编号空间，`size()` 返回匹配数 |
| 非递归 Tarjan | `tarjan.run(g)` | 结果保留所有分支，统计原题答案时只数顶点数大于 1 的分支 |
| 逐轮选取最大权边 | `prim.maximum(g)` | 作业里用异或求边权，库里从输入图读取权值 |
| 分层网络最大流 | `dinic.run(g,s,t)` | 使用 C++ 实现分层和当前弧优化，还能按输入顺序返回每条弧的流量 |

### 头文件怎样组织

使用全部算法时，写一行 `#include "GraphLib.hpp"` 即可。只用一类算法时，也可以直接包含对应模块。下表假定编译器的头文件搜索路径已指向 `include/`，两份运行脚本都会自动设置这个路径。

| 需要的功能 | 在自己的源文件中写 |
|---|---|
| 建图、导出子图和图的集合运算 | `#include "graphlib/Graph.hpp"` |
| DFS、BFS、割点、强连通分支 | `#include "graphlib/Traversal.hpp"` |
| 单源和全源最短路 | `#include "graphlib/Shortest.hpp"` |
| 一般图最小权完美匹配 | `#include "graphlib/Perfect.hpp"` |
| 生成树和中国邮递员 | `#include "graphlib/Weighted.hpp"` |
| 全部模块 | `#include "GraphLib.hpp"` |

例如，包含 `Shortest.hpp` 后就可以创建 `Graph` 和 `Dijkstra` 对象。编译器读取 `Shortest.hpp` 时会先读它包含的 `Graph.hpp`，再由 `Graph.hpp` 引入定义了 `Weight` 和 `List` 的 `Common.hpp`。调用者无须手动排列这几个文件的顺序。

下图展示完整的项目内包含关系。缩进一层表示上层直接包含下层。重复出现的模块只在第一次出现时展开。每个文件开头的 `#pragma once` 保证编译同一个源文件时，相同头文件只处理一次。

```text
GraphLib.hpp
├── Weighted.hpp
│   ├── Euler.hpp
│   │   └── Traversal.hpp
│   │       └── Graph.hpp
│   │           └── Common.hpp
│   ├── Shortest.hpp
│   │   └── Graph.hpp
│   └── Perfect.hpp
│       └── Common.hpp
├── Flow.hpp
│   └── Matching.hpp
│       └── Traversal.hpp
├── Cover.hpp
│   └── Matching.hpp
└── Planarity.hpp
    └── Coloring.hpp
        ├── Euler.hpp
        └── Matching.hpp
```

[总入口](include/GraphLib.hpp) 直接包含四个模块。例如 `Weighted.hpp` 中的中国邮递员算法会调用欧拉迹、最短路和最小权完美匹配，所以它直接包含这三个模块。`Perfect.hpp` 的输入是权值矩阵，返回类型 `Pairing` 也定义在本文件里，单独使用时只需引入公共类型和函数。

### 建议的源码阅读顺序

| 顺序 | 文件和入口 | 读完能解释的问题 |
|---|---|---|
| 1 | [GraphLib.hpp](include/GraphLib.hpp) | 为什么直接包含四个模块就能使用全库 |
| 2 | [Graph.hpp](include/graphlib/Graph.hpp) 的 `g.addEdge`、`link`、`incident` | 一条无向边为什么只有一个编号，却能从两个端点找到 |
| 3 | [Traversal.hpp](include/graphlib/Traversal.hpp) 的 `DFS`、`BFS` 和 `Traversal` | DFS 的栈与 BFS 的队列如何分别记录访问顺序 |
| 4 | [Shortest.hpp](include/graphlib/Shortest.hpp) 的 `dijkstra.run` 和 `relax` | 怎样从边编号取出权重，何时更新距离和前驱 |

### 读代码时常用的类型

| 源码写法 | 含义 | 常见用途 |
|---|---|---|
| `Weight` | `long long` | 权值、距离、容量 |
| `List`、`Groups` | `std::vector<int>`、`std::vector<List>` | 顶点序列、分支划分 |
| `Costs`、`Matrix` | `std::vector<Weight>`、`std::vector<Costs>` | 单源距离、全源距离 |
| `Pair` | `std::pair<int,int>` | 两个顶点或两个编号 |
| `HeapEntry`、`MinHeap` | 权值和整数编号组成的二元组、按二元组升序取出的优先队列 | Dijkstra 中 `first` 是距离，`second` 是顶点号。Prim 中分别是边权和边号 |
| `const Graph &g` | 对现有图的只读引用 | 多个算法共享同一张输入图 |
| `SearchResult &result` | 可修改的结果引用 | 遍历过程中写入访问顺序、前驱和深度 |

代码显式写出变量类型，使用普通成员函数、循环和条件判断。函数参数中的 `const Graph &g` 让算法读取同一张图，避免复制整张图。写在函数括号后的 `const` 表示这次调用不会修改对象本身。返回的边、列表和结果对象都是独立的值。

[Common.hpp](include/graphlib/Common.hpp) 中的 `Common` 类提供四个普通成员函数。它们直接定义在类里，多份 `.cpp` 文件可以分别包含这个头文件，再一起编译链接。

| 成员函数 | 用途 |
|---|---|
| `require(condition, message)` | 条件成立时继续执行，否则抛出带提示信息的异常。`message` 的类型是 `const std::string &`，控制台会接收并显示错误信息 |
| `plusCost(a, b)` | 计算权值之和。任意一项为 `INF` 时返回 `INF`，有限权值之和超出支持范围时报告错误 |
| `range(n)` | 生成从 `0` 到 `n - 1` 的编号列表 |
| `restore(parent, s, t)` | 沿前驱数组还原从 `s` 到 `t` 的路径，终点不可达时返回空列表 |

这四个函数以前可以直接调用，现在都通过 `Common` 对象调用。例如，先写 `Common c;`，再写 `List ids = c.range(3);`，得到的编号是 `0、1、2`。`Common` 不保存数据，只用一次时可以简写成 `Common().range(3)`，其中 `Common()` 创建一个临时对象。

短循环中，`i`、`j`、`k` 常用作下标，`x`、`y` 表示临时值，`u`、`v` 表示顶点，`e` 表示边，`id` 表示边号。读算法时可以先抓住 `distance`（距离）、`parent`（前驱）、`mate`（匹配对象）等关键数据，再看循环如何更新它们。

### 类的职责与协作

- **封装**。`Graph` 用私有成员管理边表、邻接结构和入度。通过 `addEdge` 加入一条边时，这些记录一起更新。算法通过 `incident` 和 `edge` 查询图。
- **直接调用**。每个算法都通过对象调用。比如创建 `DFS dfs;` 后，用 `dfs.run(g,s)` 从 s 开始遍历，用 `dfs.components(g)` 求无向图的全部连通分支。
- **算法复用**。复杂算法可以在内部调用已经实现的算法。例如 Johnson 先用 Bellman–Ford 计算势函数，再逐个起点运行 Dijkstra。使用者只需调用 `johnson.run(g)`。
- **状态管理**。`visit` 通过引用更新本次搜索结果。匹配中的 `HKPhase` 和 `BlossomTree` 是独立的数据结构，分别存储分层和交错树信息。每次求解都会创建新的工作数据。

### 共用辅助函数和计算结果

- **遍历**。使用者照常声明 `DFS dfs;` 或 `BFS bfs;`。两个类各有一个 `Traversal` 对象，共用起点检查、可达性判断、连通分支划分和连通性判断。`Traversal` 内部用一个布尔值选择搜索方式。DFS 的 `visit` 用栈，BFS 的 `walk` 用队列。两者用 `SearchResult` 的 `discover` 记录新顶点的父顶点和深度。
- **欧拉迹与边染色**。`Hierholzer` 和 `EulerPartition` 都通过 `UnusedEdges` 取出一条尚未走过的边。它用边号记录访问状态，从另一端遇到同一条边时会跳过它。平行边的编号不同，可以分别使用。
- **图的查询**。`degrees()` 为覆盖、欧拉划分和控制台提供各顶点的度数。`firstEdge(u,v)` 为相邻判断和匹配边号查询提供一条连接指定端点的边，不用先生成所有重边的列表。
- **编号处理**。`remaining` 统一筛选删点和删边后要保留的编号。`origin` 统一确定半边的起点。

控制台在一次操作中复用已有结果。不同模块仍可独立运行。

| 模块 | 共用的数据 |
|---|---|
| 1 | 用 `GraphPair` 统计图及其补图的边数、交集和并集大小，省去构造三张结果图的开销 |
| 3 | 用森林判定和边数判断是否为树。二分图判定与侧别输出共用 `Bipartition`。两种欧拉迹算法共用 `Euler` 中的可行性和起点检查 |
| 5 | 匈牙利、Hopcroft–Karp 和最大流归约读取同一份二分图划分 |
| 9 | 直接用返回结果的 `strong()` 判断强连通性，强连通时也能确认弱连通 |
| 11 | 用最大匹配的边号补成最小边覆盖。另算一次极大匹配，用它给出边支配近似解和点覆盖近似解 |
| 13 | 对偶图只构造一次，供面染色与输出使用 |

`Bipartition` 和 `Euler` 对象持有原图的只读引用。使用这两个对象时，应保持原图有效并且不修改它。修改图后请重新计算。单独运行算法时，仍可直接传入 `Graph`。

### 目录与职责

| 目录或文件 | 职责 |
|---|---|
| `include/GraphLib.hpp` | 总入口。所有公共类位于 `graphlib` 命名空间 |
| `include/graphlib/Common.hpp` | 类型简写、距离上限和 `Common` 类（条件检查、权值相加、编号和路径恢复） |
| `include/graphlib/Graph.hpp` | 图、边、图对的动态计数和并查集 |
| `Traversal.hpp`、`Euler.hpp` | 遍历、低点、分支、归约、欧拉迹 |
| `Matching.hpp`、`Perfect.hpp` | 基数匹配与最小权完美匹配 |
| `Shortest.hpp`、`Weighted.hpp` | 单源与全源最短路、生成树、邮递员路线 |
| `Flow.hpp`、`Cover.hpp` | 最大流、连通度、独立、覆盖及支配 |
| `Coloring.hpp`、`Planarity.hpp` | 点染色、边染色、DMP 与对偶图 |
| [app/main.cpp](app/main.cpp) | 控制台入口、菜单、读图和结果展示 |
| `run.bat`、`run.sh` | 启动应用、检查头文件或编译运行调用方 |
| `docs/course-index.md` | 教材章节与算法接口对应关系 |

## 4. 图接口与对象生命周期

`Graph g(n, directed, useMatrix)` 的后两个参数都是布尔值，默认均为 `false`。第二项为 `true` 表示有向图，第三项为 `true` 表示用邻接矩阵。只写 `Graph g(n)` 就是无向邻接表图。两种存储都用边表 `edge_list` 记录端点和权值。无向图自环在邻接枚举中出现一次，对度贡献 2。

- 邻接表模式 `useMatrix = false` 按顶点保存边号，`nearedge[u]` 列出从顶点 u 可走的边。
- 邻接矩阵模式 `useMatrix = true` 使用两个二维整数数组。先读 `k = cells[u][v]`。如果 k 为 −1，表示没有这条边。否则，`parallel[k]` 保存从 u 到 v 的全部边号。k 是数组下标，和边号分开使用。

| 成员 | 说明 |
|---|---|
| `order() / size() / directed() / storage()` | 顶点数、边数、是否有向、是否使用邻接矩阵 |
| `addVertex() / addEdge(u,v,w)` | 返回新编号。默认权值为 1，允许自环和重边 |
| `edge(id) / edges() / setWeight(id,w)` | 读单条边、读全部边、按编号改权值 |
| `incident(u) / between(u,v) / adjacent(u,v)` | 关联边号、指定端点间的所有边号、是否相邻。有向图枚举出弧 |
| `edge_multiplicity(u,v)` | 返回 u 到 v 的边数。无向图交换端点不影响结果，自环按一条边计 |
| `firstEdge(u,v)` | 返回连接 u 和 v 的第一条边的编号，没有边时返回 −1。有向图只检查从 u 到 v 的弧 |
| `degrees()` | 按顶点编号顺序返回所有顶点的度数，有向图返回总度 |
| `degree(u) / inDegree(u) / outDegree(u) / delta()` | 有向图总度为入度加出度，无向图统一返回度；delta 为最大度 |
| `removeVertices({u,v}) / removeEdges({id})` | 批量删除，重新从 0 紧凑编号。删除顶点同时删除其关联边 |
| `induced(vertices) / edgeInduced(ids)` | 点导出图依给定顶点顺序重新编号；边导出图按原端点编号升序重新编号 |
| `complement() / intersection(b) / unite(b)` | 简单无向图上按端点集合运算，顶点同号视为同一顶点。重合边保留左图权值，补边权为 1 |
| `disjointUnion(b) / join(b)` | 右图编号偏移左图阶数；联再增加所有跨图边 |
| `underlying() / read(stream,useMatrix) / write(stream)` | 底图、流式输入和输出。反向弧在底图中会成为两条平行边 |

`g.read(input)` 会在读入成功后替换 g 的内容，默认使用邻接表。需要矩阵时调用 `g.read(input,true)`。

`edgeInduced` 先用集合收集所选边的端点，随后和 `induced` 共用 `project` 完成顶点重新编号和边的复制。重复选择同一条边只保留一次，不同编号的平行边分别保留。

`complement` 按 `i < j` 的顺序枚举点对。处理顶点 i 时，先把每个邻点 j 的 `neighbor[j]` 设为 i。随后只对标记不等于 i 的顶点 j 加边。这样可以复用同一行标记，省去逐对扫描邻接表的开销。通过简单图检查后，构造补图用时 O(n²)，除结果图外只需 O(n) 的临时空间。

修改图前请保存所需的结果。删除操作后旧的顶点号、边号可能已指向其他对象。`edge(id)` 返回一条边的副本，改变副本不会影响图。要修改原图边权，请用 `g.setWeight(id,w)`。`edges()` 会复制整张边表，遍历时可以按边号逐条调用 `edge(i)`。`Graph` 具有值语义，可以保存副本对比修改前后的结果。

邻接表空间 O(n+m)，查边 O(deg(u))，枚举邻边 O(deg(u))。二维存储空间 O(n²+m)，判断相邻 O(1)，枚举出边 O(n+deg(u))。

### 两张简单无向图的动态边数统计

`GraphPair pairOfGraphs(n)` 建立两张顶点相同的空图。它只维护边集合和计数。若需要拿到实际的结果图及边权，请使用 `Graph` 的集合运算。

| 方法 | 作用 |
|---|---|
| `toggle_edges(graph_id, edges)` | 依次翻转给定点对的连边状态。端点自动按大小排序，重复翻转两次恢复原状。拒绝自环和越界顶点 |
| `complement(graph_id)` | 翻转对应的取补标记 |
| `edge_counts()` | 按顺序返回两张图实际的边数 |
| `intersection_union_edge_counts()` | 按顺序返回交集、并集的边数 |

`S1`、`S2` 存储显式翻转过奇数次的边，`inter` 记录两个集合共有的边数。令所有可能的边数为 N=n(n−1)/2。若只给第二张图取补，实际交集大小就是 |S1|−inter，并集大小是 N−|S2|+inter。两图同时取补时，交集大小为 N 减去原并集大小。所有情况下，并集大小都等于两张图的实际边数之和减去交集大小。

哈希表翻转一条边的期望时间为 O(1)，取补和两种计数查询均为 O(1)。空间随显式保存的边数增长。计数使用 `long long`。

## 5. 算法说明与接口手册

下文用对象名写调用方式。每个算法先声明一次对象，之后可以对不同的图重复调用。下表给出后续各节使用的对象名。

| 对应内容 | 对象声明 |
|---|---|
| 搜索与分块 | `DFS dfs;`、`BFS bfs;`、`DFSBlk blocks;`、`Connectivity connectivity;` |
| 树、欧拉迹与哈密尔顿条件 | `Trees trees;`、`Fleury fleury;`、`Hierholzer hierholzer;`、`Hamilton hamilton;` |
| 匹配 | `Hungarian hungarian;`、`HopcroftKarp hk;`、`Blossom blossom;`、`MinWeightPerfect matching;` |
| 单源最短路 | `Dijkstra dijkstra;`、`BellmanFord bellman;`、`DAGShortestPath dag;` |
| 全源最短路 | `FloydWarshall floyd;`、`Johnson johnson;`、`MatrixPaths slow(false);`、`MatrixPaths fast(true);` |
| 生成树和邮递员 | `Prim prim;`、`Kruskal kruskal;`、`EdmondsJohnson postman;` |
| 有向图和网络流 | `StrongOrientation orientation;`、`Tarjan tarjan;`、`FordFulkerson flow;`、`Dinic dinic;` |
| 独立、覆盖与支配 | `Cover cover;` |
| 染色 | `DCEC dcec;`、`MDMatching md;`、`EulerPartition partition;`、`MisraGries misra;`、`GreedyColoring greedy;` |
| 可平面性 | `DMP dmp;` |

以下以邻接表为默认存储。n 为顶点数，m 为边数，Δ 为最大度，F 为整数最大流值，k 为奇度顶点数。空间估计包含主要工作区和返回值。采用矩阵存储时枚举所有邻边还需要扫描 n² 个单元。

### 5.1 连通、遍历与二分图

`dfs.run(g,s)` 和 `bfs.run(g,s)` 返回 `SearchResult`，包含 `order`、`depth`、`parent` 和 `path(t)`。DFS 用 `vector<DFSInfo>` 记录当前搜索路径。栈顶的 `now` 表示当前顶点，`next_edge` 记录下一条待查边在邻接表中的位置。发现新顶点时先记录父顶点和深度，再将新顶点压栈。当前顶点的边都查完后出栈，继续检查父顶点的下一条边。BFS 用队列按非递减距离扩展，因此首次发现顶点时得到无权最短距离。DFS 的深度只反映搜索树。

- `reachable(g,s,t)` 支持有向可达性。`connected(g)`、`components(g)` 用于无向图，在尚未访问的顶点上重新启动搜索，每个分支只遍历一次。
- `Bipartition b(g);` 默认用 DFS 分配侧别。`Bipartition b(g,true);` 改用 BFS。用 `b.valid()` 判断图是否为二分图，成功后读 `b.side`。也可用 `DFSBpt check;` 和 `check.run(g)` 直接求侧别数组。
- `trees.tree(g)` 检查非空、连通及 m=n−1。`trees.forest(g)` 比较 m 与 n 减去分支数，依据是每个树分支的边数恰比顶点数少 1。

上述方法均为 O(n+m) 时间。实现会复制当前顶点的邻接编号，最坏工作空间 O(n+m)。

### 5.2 割点、桥、块与连通度

`blocks.run(g)` 在一次低点搜索中求出割点、桥和块。`discovery[u]` 为首次访问次序，`low[u]` 记录子树经过至多一条后向边能到达的最早祖先。

`stack` 保存正在搜索的顶点及其进度，`output` 保存尚未归入当前块的顶点，`edgeStack` 保存对应的边号。发现新顶点时只增加父顶点的 `children_count`。遇到后向边时用祖先的访问次序更新 low。子顶点 v 出栈时，`finish` 把它的 low 传给父顶点 u，并按以下规则处理树边 (u,v)。

1. 非根 u 满足 `low[v] >= discovery[u]` 时为割点。根有至少两个搜索树孩子时为割点。
2. `low[v] > discovery[u]` 时该树边为桥。跳过的仅是进入子树的那条边，因此同端点的另一条平行边仍可降低 low。
3. 到达块的分界时，从 `output` 弹出顶点直到包含 v，最后补入父顶点 u。同时从边栈弹出边直到包含树边 (u,v)。返回对象的 `edges[i]` 与 `vertices[i]` 对应同一个块。孤立点单独成块，自环单独记录。

`cuts` 是顶点号，`bridges` 是边号。`blockCutTree()` 先编号块，再按 `cuts` 顺序编号割点。无自环的非连通图得到块–割点森林。时间和空间均为 O(n+m)。

`connectivity.disjoint(g,s,t,false)` 求边不交路径数，改为 `true` 求内部顶点不交路径数。前者以双向单位弧表示无向边，后者再拆点并限制内部顶点的通过量。端点不受拆点容量限制。由门格尔定理，单位流量给出对应的不交路径条数。

`connectivity.edge(g)` 固定一个源点，枚举其他汇点。任意全局最小割都会把源与至少一个汇分开。`connectivity.vertex(g)` 枚举所有不相邻点对，完全图单独按 n−1 处理。两者分别至多调用 n−1 和 n(n−1)/2 次最大流，每次工作空间 O(n+m)。

### 5.3 欧拉迹与哈密尔顿问题

先创建 `Euler e(g);`。`e.exists()` 检查所有非孤立顶点的连通性与奇度顶点数量。奇度点数为 0 时可闭合，为 2 时须以奇度点为首尾。`e.circuit()` 只接受闭合情形。无边图允许零长度迹。

| 接口 | 构造方式与正确性依据 | 时间 | 空间 |
|---|---|---|---|
| `fleury.run(g)` | 每走一步重新找桥，有其他选择时避免断开尚未走过的边 | O(m(n+m)+n) | O(n+m) |
| `hierholzer.run(g)` | 沿未用边压栈，无法前进时逆序输出，相当于拼接所有局部回路 | O(n+m) | O(n+m) |

两者返回 `Trail`。`vertices` 为访问序列，`edges` 为原图边号，`closed()` 判断是否闭合。平行边依据编号区分。

`hamilton.pathToCycle(g)` 加一个与所有旧顶点相连的顶点，删掉该顶点即可将新图中的哈密尔顿圈还原为原图的哈密尔顿路。`hamilton.cycleToPath(g,v)` 复制 v 的邻接关系，在 v 和副本上各接一片叶子，迫使新图的哈密尔顿路在两片叶子处起止。前者要求至少两个顶点，后者要求至少三个顶点。

`hamilton.dirac(g)` 检查最小度是否至少 n/2，`hamilton.ore(g)` 检查每对非邻点的度和是否至少 n。只用于简单无向图。**返回 false 时仍有可能存在哈密尔顿圈**，例如六边形。没有把充分条件用作充要判定。实现中的简单图校验需 O(m log(m+1)) 时间，Ore 检查在邻接表上另需 O(n²+nm)。

### 5.4 匹配

分别调用 `hungarian.run(g)`、`hk.run(g)` 或 `blossom.run(g)`，都能获得 `Matching`。`mate[u]` 为与顶点 u 配对的顶点编号，−1 表示未饱和。`size()` 统计匹配边数，`perfect()` 判断是否全部饱和，`edges(g)` 取出边号。基数匹配不优化权值。

| 类 | 算法要点 | 时间上界 | 工作空间 |
|---|---|---|---|
| `Hungarian` | 从二分图左侧出发，DFSAP 沿交错边寻找增广路，回溯时翻转 | O(n(n+m)) | O(n+m) |
| `HopcroftKarp` | HKInit 同时初始化自由点，HKBFS 定位最短层，HKPaths 沿层次一次增广多条路径 | O((n+m)√n) | O(n+m) |
| `Blossom` | 一般图交错林中识别奇圈，找公共基点，缩花并调整前驱，找到自由端点后恢复增广路 | 简单图 O(n³)，多重图保守计 O(n(n²+m)) | O(n+m) |

`HKPhase` 只给左侧顶点建邻接表 `edge`。左右侧的匹配分别保存在 `left_match` 和 `right_match`。顶点 0 已有实际含义，故用 n 代表空匹配。每轮 `bfs()` 用数组队列 `q` 和下标 `head` 计算分层，`dist[n]` 保存通往空匹配的最短层数。`dfs(u)` 只向下一层搜索，一旦到达 n 就沿路更新配对。输出时空匹配统一转换成 `mate` 中的 −1。

每次增广都会使匹配大小增加 1。没有增广路时匹配最大。缩花保留增广路存在性，解决了奇圈两种交替方向造成的冲突。

`matching.run(w)` 是独立的**一般图最小权完美匹配**。输入为偶数阶对称代价矩阵，`INF` 表示缺边，对角线忽略。返回 `cost` 和 `pairs`。带权花算法维护顶点与奇集的对偶量，在紧边上生长交错林、收缩和展开奇圈。对偶调整保持松弛量非负，最终完美匹配由紧边组成，正对偶量的奇集满足对应紧约束。每次事件扫描候选对，保守时间 O(k⁴)，空间 O(k²)。缺少完美匹配时抛异常。

### 5.5 单源最短路和差分约束

`Paths` 的构造函数对应 Initialize-Single-Source，源距为 0，其他点为 `INF`。`relax(u,v,id,w)` 只接受严格更小的距离，同步记录前驱点和边。`distance[t]` 给出距离，`edge[t]` 给出最后一条边，`path(t)` 从前驱链恢复路径。

| 调用 | 适用范围、关键不变量 | 时间 | 空间 |
|---|---|---|---|
| `dijkstra.run(g,s)` | 非负权，最小堆弹出当前有效最短距离，跳过过期项 | O(n+m log(m+2)) | O(n+m) |
| `bellman.run(g,s)` | 可含负边。最多 n−1 轮覆盖所有简单路，再有松弛说明源可达负环 | O(n+nm) | O(n) |
| `dag.run(g,s)` | 按入度拓扑排序。处理顶点时所有前驱已完成松弛，允许负边 | O(n+m) | O(n+m) |

Bellman–Ford 的 `negativeCycle` 为真时不提供路径。与源点不连通的负环不会使该次单源查询失败。无向负边可来回经过，形成负权闭走。

`DifferenceConstraints system(n)` 的 `add(u,v,b)` 表示 `x[v]−x[u] ≤ b`。`solve()` 加入零权超源并调用 Bellman–Ford。每条最短路三角不等式都对应一个约束。存在负环时将不等式相加会产生矛盾，程序报告不可行。

### 5.6 全源最短路

四种策略都返回 `AllPaths`。其中 `MatrixPaths slow(false);` 使用逐次扩展，`MatrixPaths fast(true);` 使用重复平方。`distance[s][t]` 是距离，`path(s,t)` 是路径。平行边取最小权值。存在任意负环时拒绝整次查询。

| 调用 | 原理 | 时间 |
|---|---|---|
| `slow.extend(a,b)` | 最小加法矩阵积，枚举拼接点 k，取 a[i][k]+b[k][j] 的最小值 | O(n³) |
| `slow.run(g)` | 反复与原权矩阵相乘，每次扩大一条边的预算 | O(n⁴) |
| `fast.run(g)` | 重复平方，每步把允许边数翻倍 | O(n³ log(n+1)) |
| `floyd.run(g)` | 按编号逐步开放中间点，每对端点比较经过 k 和不经过 k 的距离 | O(n³) |
| `floyd.closure(g)` | 用逻辑或、与更新可达关系，含自身可达 | O(n³) |
| `johnson.run(g)` | 先求势函数 h，用 w+h[u]−h[v] 获得非负边权，逐源运行 Dijkstra 再还原 | O((n+1)(n+m)+nm log(m+2)) |

矩阵方法把路径边数预算扩展到至少 n 以检测长度为 n 的负环。恢复路径时对每个源只遍历满足最短路等式的边，按首次抵达建立前驱树，避免零权圈使前驱链循环。Johnson 直接保存各次 Dijkstra 的前驱。矩阵算法占用 O(n²) 空间，Johnson 含重赋权图占 O(n²+m)。

### 5.7 最小、最大生成树与中国邮递员问题

- `prim.run(g)` 从一个顶点开始，取跨越已选集合的最小权边。邻接表使用最小堆，时间 O(n+m log(m+2))。邻接矩阵逐轮扫描顶点，时间 O(n²+m)。
- `prim.maximum(g)` 每轮在未访问顶点中选取连接权值最大的顶点 r，再更新其邻点。每个 `PrimNode` 记录当前最佳边权 d、边号 id 和访问标记 visited。初值为 `-INF`，因此负权边也能被选中。时间 O(n²+m)。若按作业题意建完全图，每对 i < j 的边权取 `min(t[i] ^ b[j], b[i] ^ t[j])`。显式保存完全图需要 O(n²) 空间。
- `kruskal.run(g)` 将边权和边号组成二元组，先按权值、再按边号排序，通过带路径压缩和按秩合并的并查集排除环。时间 O(n+m log(m+2))。
- 上述生成树算法都依据割性质选安全边，返回 `SpanningTree.edges` 和 `weight`，占用 O(n+m) 空间。允许负权和重边，遇到非连通的非空图会抛异常。

`postman.run(g)` 处理非空连通、边权非负的无向图，返回 `PostmanRoute.cost` 和 `tour`。设奇度顶点数为 k。

1. 从每个奇度点运行 Dijkstra，建立奇度顶点的距离完全图并保留最短路前驱。
2. 用最小权完美匹配决定配对。任意闭合邮路补走的边都要修复原图奇偶性，可分解为连接奇度点的路和若干非负权闭走。
3. 对每个匹配对复制原图的一条最短路。这一步使所有顶点度变偶，额外总权值达到配对下界。
4. 运行 Hierholzer，将复制边映射回原始边号。检查输出时允许同一原边出现多次。

若新增边数为 r，时间保守计为 O(k(n+m log(m+2))+k⁴+n+m+r)，空间 O(kn+k²+n+m+r)。该算法与全源最短路中的 Johnson 是两个不同的过程。

### 5.8 有向图与流网络

`orientation.possible(g)` 检查无向图连通且无桥。`run(g)` 将 DFS 树边从父指向子，将非树边从后代指向祖先。无桥保证每条树边下方有返回路径，因而存在双向可达性。

`tarjan.run(g)` 用两个栈实现 DFSSCC。`stack` 模拟递归调用，`component` 保留尚未划分的顶点。`p[r].next` 记住下一个邻点的位置。只有指向栈内已访问顶点的弧才用对方的访问次序更新 low。回溯时把子顶点的 low 传给父顶点。当 low 回到当前顶点次序时，弹出一个强连通分支。`components` 列出各组，`group[v]` 给出分组编号，`condensed` 合并强连通分支且去掉自环与重复弧。`strong(g)` 判强连通，`weak(g)` 在底图上判连通。以上方法在邻接表上为 O(n+m) 时间和空间。

`flow.run(g,s,t)` 接受有向网络、非负整数容量和两个不同端点。每次在残量网络中用 DFS 找增广路，沿路按瓶颈容量增流。每条弧独立保留反向残量弧，允许撤销旧流量，原图中的反向弧和并行弧仍可分别统计。自环取零流，不影响最大流值。

`dinic.run(g,s,t)` 与 Ford–Fulkerson 共用 `ResidualNetwork` 和 `FlowResult`。模块 10 运行 Dinic。`bfs(network,s)` 从源点开始分层，源点层号为 1，未到达的点为 0。`dfs(network,r,flow)` 只沿剩余容量为正且层号恰好多 1 的弧前进。`next[r]` 记录当前要尝试的弧，失败后向后移动。当前层次图无法继续增流时重新分层，直到汇点不可达。时间上界 O(n²m+n)，空间 O(n+m)。

| 返回字段 | 解释 |
|---|---|
| `value` | 从源到汇的最大流值 |
| `flow[i]` | 输入第 i 条弧的最终流量 |
| `sourceSide[v]` | 最终残量网络中从源能到达 v 时为 1 |
| `cut` | 从源侧指向另一侧的原始弧容量和 |
| `residual` | 只保存正剩余容量的残量网络，省略自环 |

汇点不再可达时，源侧形成的割容量等于已得流量，可验证最优性。Ford–Fulkerson 的时间为 O((F+1)(n+m))，空间为 O(n+m)。`flow.multi(g,sources,sinks)` 使用超源 n、超汇 n+1，返回对象包含新增弧，前 m 项仍对应输入弧。`flow.bipartite(g)` 将二分图转为单位容量网络，流量为 1 的跨侧边组成匹配。

### 5.9 独立、覆盖和支配

`Cover` 中涉及边的函数返回边号，涉及点的函数返回顶点号。下表中“极大”表示无法再增加元素，“最大”表示所有可行集合中基数最大。

| 方法 | 选取规则与保证 |
|---|---|
| `blossom.run(g).edges(g)` | 最大边独立集，即最大匹配 |
| `cover.minimumEdgeCover(g)` | 最大匹配后为每个未饱和点补任意关联边。无孤立点时边数为 n−匹配数，有孤立点则无解 |
| `cover.maximalMatching(g)` | 按边序选两个端点均空闲的边。剩余边必与已选边相邻，得到极大匹配和边支配近似解 |
| `cover.independent(g)` | 选剩余图中最小度点并删闭邻域，所选点互不相邻 |
| `cover.vertexCover(g)` | 收集极大匹配的两个端点，覆盖所有边。任意点覆盖至少选取每条匹配边的一个端点，因此为 2 近似 |
| `cover.dominating(g)` | 选剩余图中最大度点并删闭邻域，删除的每个点都被本轮选择支配 |

已有同一张无向无自环图的最大匹配边号时，`cover.completeEdgeCover(g, ids)` 可以直接为未饱和顶点补边。`cover.endpoints(g, ids)` 返回各条边的两个端点，传入极大匹配的边号即可得到点覆盖近似解。

最小边覆盖的主要开销来自最大匹配。极大匹配、边支配和点覆盖近似只需 O(n+m) 时间。点独立和点支配在简单图上使用动态剩余度与线性选点，计入简单图检查为 O(n²+m log(m+1))。辅助存储 O(n+m)。近似接口保证可行性，不承诺最优。

### 5.10 边染色与点染色

所有染色结果包含 `color` 和 `count()`。边染色按边号索引，点染色按顶点号索引。

- `dcec.run(g)` 用分治法得到二分图的正常 Δ 边染色。最大度为奇数时，`md.run(g)` 先分别求覆盖两侧最大度顶点的匹配，再沿对称差的交替路和偶圈合并，用一个颜色消去一层。最大度为偶数时，`partition.run(g)` 优先从奇度点出发提取极长迹，沿每条迹交替分配边，使两部分最大度均不超过原上界的一半。递归使用互不重叠的色集。最大度顶点需要 Δ 种颜色，构造达到该下界。
- `misra.run(g)` 用于一般简单图。对未染边构造极大扇，在两种颜色的交替路上翻转，再旋转适当前缀，为最后一条边释放共同可用色。最多使用 Δ+1 色。
- `greedy.run(g)` 先按度数将顶点放入对应的桶，再从最大度到最小度依次取出，同度顶点按编号升序排列，每次选邻点未用的最小正颜色。已染邻点最多 Δ 个，故最多使用 Δ+1 色。未计算精确色数。

欧拉划分是 O(n+m)。DCEC 每个递归节点至多做两次二分图匹配，按至多 O(Δ+1) 个节点保守计为 O((Δ+1)(n+m)√n)，工作空间保守计 O((n+m) log(Δ+2))。Misra–Gries 逐次扫描中心的邻边扩展扇，时间 O(m(n+Δ²)+n)，空间 O(n(Δ+1)+m)。贪心点染色的分桶与邻边扫描共需 O(n+m+Δ) 时间，空间 O(n+Δ)，适用于邻接表存储的无自环图。

### 5.11 可平面性、嵌入与对偶

`dmp.run(g)` 返回 `Embedding`。先按块分解，桥和自环直接给出边界。一般块中从一个圈出发，先建两个反向的面边界。

1. 将未嵌入的边按嵌入外部的连通关系分为片段，单条弦也可独立成段。
2. 对每个片段找出固定点。只有边界同时经过其全部固定点的面才允许放入该片段。
3. 某片段无可用面时判不可平面。优先处理只有一个可用面的片段，把连接两个固定点的内部路嵌入该面，并把面分裂为两个。
4. 各块成功后，在公共割点处拼接旋转次序，沿半边枚举面，将不同连通分支的外面合并为面 0。

`planar` 为假时不能构造对偶。成功时 `faces[f]` 给出面 f 的半边序列。原边 i 的正向半边编号为 2i，反向为 2i+1。`faceOf[d]` 是半边 d 所属的面。非连通图的面 0 可能包含多段独立边界。它是组合嵌入，不包含绘图坐标。

`dual()` 把每条原边两侧的面连接起来，桥会产生对偶自环。`faceColoring()` 忽略对偶图的自环并合并平行边，后调用贪心点染色，只保证相邻面异色。欧拉关系 n−m+f=1+c，其中 c 是连通分支数。判定依据来自实际嵌入过程。

本实现每次更新都重建片段和可容纳面集合，令 N=n+m，保守时间 O(N³)，工作空间 O(N²)。适合课堂规模的图。

## 6. 使用边界与排错

- **数值范围**。权值与容量使用有符号 `long long`。`INF` 为该类型最大值的四分之一。有限权值、路径中间和、容量累加与配对的对偶运算均需留在 `(-INF, INF)`。超出支持范围时会报错。小数可先按统一比例转为整数。
- **图类型**。并非所有接口都接受自环、重边或有向图。简单图上的 Dirac、Ore、Misra–Gries、点独立和点支配会检查输入。有向图应使用可达性和强、弱连通接口。无向图空图的 `connected` 按分支数至多为 1 处理，空图不算树。
- **性能**。普通 DFS、割点分块和 Tarjan 强连通分支使用显式栈。二分图的深度优先判定、Dinic 的增广等仍使用递归，处理深链时要注意系统栈大小。逐次扩展法需要 O(n⁴) 时间，大图可考虑 Johnson 或 Floyd–Warshall。整数容量很大时，Ford–Fulkerson 可能需要多次增广，可选用 Dinic。
- **异常**。不适用的图、非法顶点和不存在的可行解通常抛 `std::invalid_argument`，无效边号可能抛 `std::out_of_range`。数值过大抛 `std::overflow_error`。可通过 `std::exception` 统一捕获。
- **环境**。若找不到 g++，检查编译器的 bin 目录是否已加入 PATH。Windows 脚本设置 UTF-8 代码页。若手动启动程序出现乱码，请在 UTF-8 终端中执行。脚本无需联网，也不安装任何依赖。

## 7. 教材与范围

1. 程龚，《图论与算法》，清华大学出版社，2024 年 4 月第 1 版，ISBN 978-7-302-66043-9。覆盖第 1～5 章、第 6 章 §6.1～6.3、第 7～10 章。
2. Thomas H. Cormen、Charles E. Leiserson、Ronald L. Rivest、Clifford Stein，*Introduction to Algorithms*，第 3 版，第 24、25 章。

编号 6.4 的 Edmonds–Johnson 位于 §6.3，已纳入项目。§6.4 的旅行商算法、OT 自选调研拓展和后续抽象代数部分不在本库范围内。
