# 00 - 总体计划（mini-graph）

mini-graph 是一个模仿 **Boost Graph Library (BGL)** 的教学用 C++17 纯头文件图算法库。
目标不是性能或完备性，而是把 BGL 的核心设计思想用尽量少的代码完整地复现出来，
方便学习“一个现代的泛型图算法引擎是如何搭建起来的”。

## BGL 的核心设计思想

1. **图概念（Graph Concepts）与 `graph_traits`**
   算法不依赖具体的图类型，而是只依赖一组“概念”：
   `IncidenceGraph`（out_edges/source/target）、`VertexListGraph`（vertices/num_vertices）、
   `EdgeListGraph`（edges）、`BidirectionalGraph`（in_edges）、`AdjacencyMatrix`（edge(u,v)）……
   类型信息通过 `graph_traits<G>` 萃取，操作通过 **自由函数** 提供（便于对第三方类型做适配）。
2. **属性映射（Property Map）**
   顶点/边上的数据（权重、距离、颜色……）与图结构解耦，统一通过 `get/put` 访问。
3. **访问者（Visitor）**
   BFS/DFS 等遍历算法在关键事件点回调访问者，用户由此“插入”自定义逻辑；
   Dijkstra、Prim 等算法本身就是 BFS 访问者模式的特化。
4. **多种存储结构**
   `adjacency_list`（通用、可变）、`adjacency_matrix`（稠密）、
   `compressed_sparse_row_graph`（只读、缓存友好），同一套算法都可以运行。
5. **适配器（Adaptor）**
   `reverse_graph`、`filtered_graph` 在不复制数据的前提下呈现另一种“视图”。

## 目录结构

```
include/mini_graph/   纯头文件库
tests/                单元测试（自带极简 gtest 风格框架，零依赖）
examples/             示例程序
docs/                 每个提交对应一篇文档
```

## 提交计划（每个功能一个提交，并附一篇文档）

| 编号 | 主题 | 主要内容 |
|----|------|---------|
| 00 | 工程骨架 | CMake、测试框架、本计划 |
| 01 | graph_traits 与 adjacency_list | 选择器 directedS/undirectedS/bidirectionalS、描述符、迭代器、自由函数接口、捆绑属性 |
| 02 | 属性映射 | get/put 概念、iterator_property_map、associative/constant/identity、捆绑属性映射 |
| 03 | 访问者与 BFS | 颜色映射、bfs_visitor、事件访问者（record_distances 等） |
| 04 | DFS 及其应用 | depth_first_search/visit、边分类、拓扑排序、环检测 |
| 05 | 可修改优先队列 + Dijkstra | d_ary_heap_indirect（支持 decrease-key）、relax、dijkstra |
| 06 | Bellman-Ford 与 DAG 最短路 | 负权边、负环检测 |
| 07 | 最小生成树 | disjoint_sets（并查集）、Kruskal、Prim |
| 08 | 连通分量 | connected_components、strong_components（Tarjan） |
| 09 | adjacency_matrix | 稠密图存储，O(1) edge(u,v) |
| 10 | CSR 图 | compressed_sparse_row_graph |
| 11 | 图适配器 | reverse_graph、filtered_graph |
| 12 | 最大流 | Edmonds-Karp（残量网络、反向边映射） |
| 13 | A* 搜索 | 启发式函数、astar_search |
| 14 | 图 I/O | write_graphviz、边表读写，示例程序 |

## 构建与测试

```powershell
cmake -S . -B build -G Ninja   # 或 "MinGW Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure
```

## 与 Boost 的主要差异（为教学而做的简化）

- 只支持 `vecS` 顶点存储：顶点描述符就是 `std::size_t` 下标，天然具备 `vertex_index`。
- 不实现 Boost 的“命名参数”（`weight_map(...).distance_map(...)`），改用显式参数 + 重载默认值。
- 不使用 Boost.Concept 检查，用 C++17 的 `static_assert`/SFINAE 做少量约束。
